using System.Collections.Generic;
using UnityEngine;
using System;
using FoodKind = SpeciesDefinition.Food;
using Behaviour = SpeciesDefinition.Behaviour;
using Mode = GameSession.State;
using Morsel = FoodSystem.Piece;
using Random = UnityEngine.Random;

public sealed partial class Dive : MonoBehaviour {
    class Animal {
        public Transform model;
        public MeshRenderer renderer;
        public Animal opponent;
        public SpeciesDefinition profile;
        public int hp,portions;
        public float timer,fear,phase,windup,carcassLife,gut,playerThreat;
        public bool aimingAtPlayer, removed;
        public Vector3 home,recoil;
        public bool Dead => removed || hp <= 0;
    }
    readonly List<Animal> school=new List<Animal>();
    FoodSystem food;
    ModelPool fishModels;
    BloodPlumePool plumePool;
    readonly List<Transform> brood=new List<Transform>();
    readonly Mesh[] models=new Mesh[4];
    readonly Material[][] modelMaterials=new Material[4][];
    readonly Mesh[][] modelLods=new Mesh[4][];
    // Hand-made models in Resources/Creatures/<id>, indexed like models[]; others keep ReefMesh.Fish().
    static readonly string[] creatureArt={null,"amphiprion_ocellaris",null,"cephalopholis_miniata"};
    SpeciesDefinition[] species;
    SpeciesDefinition juvenileChromis;
    Material skin;Mesh eggMesh;Transform hero;MeshRenderer heroRenderer;PlayerController player;ChaseCamera chaseCamera; AudioSource sound; AudioClip snap,whiff,swallow;
    ReefAudio audioMix;
    MaterialPropertyBlock jawPose;
    static readonly int JawOpen=Shader.PropertyToID("_JawOpen");
    Camera cam => chaseCamera.View;
    readonly BiteResolver bite = new BiteResolver();
    Func<Vector3, Vector3, bool> biteContact;
    float bitePunch;
    Vector3 hitLocation;
    const float DamageDuration=.58f;
    float damageTime,eggTime,forageTime,rivalTime,nestExposure;
    Vector3 reserveNest,activeNest;
    bool nestUnderThreat,clownfishWarned;
    int biteDamage;
    enum FirstGoal {FindFood,ReturnToShelter,ScavengeCatch,ContestCatch,Complete}
    FirstGoal firstGoal;
    Animal firstCatch;
    Animal scavenger,denGuard;
    Vector3 hideout,denPoint;
    bool heardScavenger,guardRetreated,visitedOuterSchool;
    float denHoldTime;
    int broodFed,provisions,forageIndex;
    float stamina,health,gut,digested,cooldown,ouch;
    int level,kills;Animal wholePrey;Morsel nearFood;
    const float DenHoldRequired=12f, DenRadius=2.4f;
    float GrowthThreshold => PlayerProfile.NutritionForStage(level + 1);
    GameSession session;
    RampageRules rampageRules;
    RampageRound rampage;
    enum DiveMode { FreeSwim, Timed, Nursery }
    DiveMode selectedMode;
    DiveMode activeMode = DiveMode.Nursery;
    float preyRefillTime, freshStartTime;
    bool firstMealComplete, returnedToShelter;
    Vector3 freeSwimShelter;
    Animal pursuingShelterThreat;
    Animal freeSwimCatch, catchRival;
    Vector3 schoolAlarmOrigin;
    float schoolAlarmTime;
    float firstMealHintTime, firstMealFeedback;
    Mode mode => session.Current;
    enum PlayerSpecies{Clownfish=1,Grouper=3}
    PlayerSpecies playerSpecies=PlayerSpecies.Clownfish;
    PlayerSpecies highlightedSpecies=PlayerSpecies.Clownfish;
    bool RaisesBrood=>playerSpecies==PlayerSpecies.Clownfish;
    bool FreeSwimClownfish => rampage?.FreeSwim == true && RaisesBrood;
    bool FreeSwimHind => rampage?.FreeSwim == true && !RaisesBrood;
    bool HasFreeSwimCatch => freeSwimCatch != null && !freeSwimCatch.removed && freeSwimCatch.portions > 0;
    SpeciesDefinition PlayerProfile => species[(int)playerSpecies];
    string PlayerName => PlayerProfile.displayName;
    enum Nest{Empty,Eggs,Fry,Complete} Nest nest;
    static Vector3 StartPoint{get{return new Vector3(0,-3.8f,-12);}}
    static Vector3 NestPoint{get{return StartPoint+new Vector3(-.75f,-.65f,1.6f);}}
    static readonly Vector3 HuntStart=new Vector3(-4.1f,-3.8f,-8.2f);
    static readonly Vector3 HuntingLane=new Vector3(-2.1f,-3.8f,-5.8f);
    static readonly Vector3 OuterSchool=new Vector3(0,-3.3f,9f);
    const float ShelterRadius=1.65f;
    const float HatchDuration=14f, NestExposureLimit=5f, NestThreatRadius=4.2f;
    Vector3 PrimaryShelter => FreeSwimClownfish ? freeSwimShelter : NestPoint;
    bool InShelter => NearNursery(PrimaryShelter, ShelterRadius) || NearNursery(reserveNest, ShelterRadius);
    bool ProtectedFromPredators => rampage?.Protected == true
        || (rampage == null || FreeSwimClownfish) && RaisesBrood && InShelter;
    bool NearNursery(Vector3 site,float reach)=>(hero.position-site).sqrMagnitude<reach*reach
        &&!LagoonWorld.BlocksSight(hero.position,site);
    bool IsNestThreatened(Vector3 site)=>scavenger!=null&&!scavenger.Dead
        &&(scavenger.model.position-site).sqrMagnitude<NestThreatRadius*NestThreatRadius
        &&!LagoonWorld.BlocksSight(scavenger.model.position,site);
    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    static void Launch(){if(!FindObjectOfType<Dive>())new GameObject("Abyssborne").AddComponent<Dive>();}
    void Start(){
        Random.InitState(731);Application.targetFrameRate=60;
        jawPose=new MaterialPropertyBlock();
        skin=new Material(Resources.Load<Shader>("Lagoon"));
        fishModels = new ModelPool(skin, 128);
        plumePool = new BloodPlumePool();
        species = new[]
        {
            SpeciesDefinition.LoadNursery("Chromis"),
            SpeciesDefinition.LoadNursery("Clownfish"),
            SpeciesDefinition.LoadNursery("CoralSentinel"),
            SpeciesDefinition.LoadNursery("Grouper")
        };
        juvenileChromis = SpeciesDefinition.LoadNursery("JuvenileChromis");
        rampageRules = Resources.Load<RampageRules>("NurseryRules/Rampage");
        LagoonWorld.Create();
        var texturedSkin=Resources.Load<Shader>("LagoonTextured");
        for(int i=0;i<4;i++){
            var art=creatureArt[i]!=null?CreatureArt.Load(creatureArt[i],texturedSkin):null;
            models[i]=art!=null?art.mesh:ReefMesh.Fish(i);
            modelMaterials[i]=art!=null?art.materials:new[]{skin};
            modelLods[i]=art?.lods;
        }
        var chunk=new ReefMesh();chunk.Limb(Vector3.down*.10f,Vector3.up*.11f,.17f,.07f,LagoonWorld.Tint("A92E44"),LagoonWorld.Tint("FFAC87"));
        Mesh morselMesh=chunk.Finish("Morsel");
        var plankton=new ReefMesh();
        Color green=LagoonWorld.Tint("3E9952"),tip=LagoonWorld.Tint("DEFF89");
        for(int blade=0;blade<5;blade++){
            float angle=blade*2.39996f;
            Vector3 root=new Vector3(Mathf.Cos(angle),0,Mathf.Sin(angle));
            plankton.Limb(root*.04f,root*.13f+Vector3.up*(.13f+.026f*blade),.045f,.009f,green,tip,8);
        }
        food = new FoodSystem(morselMesh, plankton.Finish("Plankton patch placeholder"), skin);
        var egg=new ReefMesh();
        Color shell=LagoonWorld.Tint("FFD38B"),baseColor=LagoonWorld.Tint("BA6C3C");
        egg.Limb(Vector3.down*.1f,Vector3.down*.045f,.025f,.10f,baseColor,shell,12);
        egg.Limb(Vector3.down*.045f,Vector3.up*.08f,.10f,.084f,shell,shell,12);
        egg.Limb(Vector3.up*.08f,Vector3.up*.14f,.084f,.014f,shell,LagoonWorld.Tint("FFF8CC"),12);
        eggMesh=egg.Finish("Clownfish egg");
        hero=LagoonWorld.Model("Player • " + PlayerName,models[PlayerProfile.prototypeMesh],skin).transform;
        heroRenderer=hero.GetComponent<MeshRenderer>();
        DressHero(PlayerProfile);
        player = new PlayerController(hero);
        chaseCamera = new ChaseCamera();
        session = new GameSession(ResetDive);
        biteContact = TryBiteTarget;
        sound=gameObject.AddComponent<AudioSource>(); snap=BiteSound(true);whiff=BiteSound(false);swallow=Tone("Feed",430,.16f);
        audioMix=gameObject.AddComponent<ReefAudio>();
        session.Initialize();
    }
    AudioClip Tone(string label,float hz,float duration){
        int len=(int)(22050*duration);var samples=new float[len];
        float phase=0;for(int i=0;i<len;i++){float t=(float)i/len;phase+=2*Mathf.PI*hz*(1-.55f*t)/22050;samples[i]=Mathf.Sin(phase)*Mathf.Sin(Mathf.PI*t)*Mathf.Exp(-5*t)*.32f;}
        var clip=AudioClip.Create(label,len,1,22050,false);clip.SetData(samples,0);return clip;
    }
    static AudioClip BiteSound(bool contact){
        const int rate=22050;
        var samples=new float[(int)(rate*(contact?.19f:.13f))];
        var random=new System.Random(contact?119:57);
        float previousNoise=0,phase=0;
        for(int i=0;i<samples.Length;i++){
            float t=i/(float)samples.Length;
            float noise=(float)random.NextDouble()*2-1;
            previousNoise=Mathf.Lerp(previousNoise,noise,.18f);
            phase+=2*Mathf.PI*Mathf.Lerp(contact?220:160,65,t)/rate;
            float envelope=Mathf.SmoothStep(0,1,t*45)*Mathf.Exp(-5*t)*(1-t);
            samples[i]=envelope*(previousNoise*(contact?.60f:.43f)+Mathf.Sin(phase)*(contact?.35f:.10f));
        }
        var clip=AudioClip.Create(contact?"Jaw contact":"Water snap",samples.Length,1,rate,false);
        clip.SetData(samples,0);
        return clip;
    }
    Animal Spawn(int speciesIndex, Vector3 position, bool juvenile = false)
    {
        SpeciesDefinition profile = juvenile ? juvenileChromis : species[speciesIndex];
        position = LagoonWorld.FindOpenWater(position, profile.spawnScale);
        var animal = new Animal
        {
            profile = profile,
            home = position,
            hp = profile.spawnHealth,
            portions = profile.carcassPortions,
            phase = Random.value * 6
        };
        int prototype = profile.prototypeMesh;
        animal.model = fishModels.Rent(profile.displayName, models[prototype], position, profile.spawnScale,
            modelMaterials[prototype], modelLods[prototype]);
        animal.renderer = animal.model.GetComponent<MeshRenderer>();
        school.Add(animal);
        return animal;
    }
    void ResetDive(){
        Random.InitState(731);
        foreach (Animal animal in school) ReleaseAnimal(animal);
        school.Clear();
        food.Clear();
        plumePool.Clear();
        ClearBrood();
        rampage = activeMode == DiveMode.Nursery ? null
            : new RampageRound(rampageRules, RaisesBrood, activeMode == DiveMode.FreeSwim);
        preyRefillTime = rampageRules.preyRefillSeconds;
        freshStartTime = 0;
        firstMealComplete = returnedToShelter = false;
        pursuingShelterThreat = null;
        freeSwimCatch = catchRival = null;
        schoolAlarmTime = 0;
        if (FreeSwimClownfish) freeSwimShelter = LagoonWorld.FindOpenWater(NestPoint, PlayerProfile.spawnScale);
        firstMealHintTime = 120;
        firstMealFeedback = 0;
        ResetPlayer();
        digested=0;kills=0;
        firstGoal=FirstGoal.FindFood;firstCatch=null;
        scavenger=denGuard=null;
        heardScavenger=guardRetreated=visitedOuterSchool=false;denHoldTime=0;
        hideout=LagoonWorld.FindOpenWater(new Vector3(-11.2f,-7.15f,-11.3f),1.58f);
        denPoint=LagoonWorld.FindOpenWater(new Vector3(-9.2f,-6.7f,17.5f),1.58f);
        nest=Nest.Empty;provisions=broodFed=forageIndex=0;forageTime=5;rivalTime=12;
        reserveNest=LagoonWorld.FindOpenWater(new Vector3(-4.6f,-4.65f,-13.6f),1.13f);
        activeNest=NestPoint;
        eggTime=nestExposure=0;
        nestUnderThreat=clownfishWarned=false;
        for(int i=0;i<68;i++){int k=i<53?0:i<60?1:i<66?2:3;
            float x=Random.Range(-29f,29),z=k==3?Random.Range(10f,33):Random.Range(-28f,29);
            if(i<9){x=HuntingLane.x+Random.Range(-.9f,.9f);z=HuntingLane.z+Random.Range(-.9f,.9f);}
            if(k==3){x=i==66?2:-3;z=i==66?2:16;}
            float elevation=i<9?HuntingLane.y+Random.Range(-.3f,.3f):-4.5f+Random.Range(-.6f,.6f);
            if(i>=9&&i<45){
                int group=(i-9)/12;
                x=(group-1)*8+Random.Range(-2.7f,2.7f);z=3+group*5+Random.Range(-2.5f,2.5f);
                elevation=-2.5f-group*.8f+Random.Range(-.58f,.58f);
            }
            bool juvenile=i<3;
            if(juvenile){
                x=HuntStart.x+.86f+i*.53f;
                z=HuntStart.z+1.32f+i*.54f;
                elevation=HuntStart.y+.08f+i*.12f;
            }
            Vector3 position=new Vector3(x,Mathf.Max(LagoonWorld.Bed(x,z)+1.2f,elevation),z);
            if(i==66&&RaisesBrood)position=new Vector3(3.2f,-4.15f,-5.5f);
            if(i==67&&!RaisesBrood)position=denPoint+new Vector3(1.5f,.28f,.65f);
            Animal fish=Spawn(k,position,juvenile);
            if(i==66)scavenger=fish;
            if(i==67&&!RaisesBrood&&activeMode==DiveMode.Nursery)denGuard=fish;
            if(juvenile){
                fish.phase=i*.22f;
                fish.model.rotation=Quaternion.LookRotation(HuntingLane-HuntStart);
            }
            if(i>=9&&i<45)fish.phase=((i-9)/12)*1.7f+Random.Range(-.24f,.24f);
        }
        food.Drop(LagoonWorld.FindOpenWater(StartPoint+new Vector3(-.25f,0,1.35f),.25f),FoodKind.Plankton);
        for(int i=0;i<5;i++)DropForage();
    }

    float RampageSizeNutrition => rampage.SizeProgress * PlayerProfile.NutritionForStage(int.MaxValue);

    void ResetPlayer()
    {
        float nutrition = rampage == null ? 0 : RampageSizeNutrition;
        player.Reset(RaisesBrood ? StartPoint : HuntStart, PlayerProfile, models[PlayerProfile.prototypeMesh], nutrition,
            rampage?.ExtraSizeMultiplier ?? 1);
        DressHero(PlayerProfile);
        health = PlayerProfile.playerHealth;
        stamina = 100;
        level = rampage?.Stage ?? 1;
        gut = cooldown = ouch = damageTime = bitePunch = 0;
        wholePrey = null;
        nearFood = null;
        bite.Reset();
        heroRenderer.enabled = true;
        SetJaw(heroRenderer, 0);
        if (!RaisesBrood) player.FaceOnSpawn(HuntingLane);
        chaseCamera.Reset(hero, BiteResolver.Mouth(hero, PlayerProfile));
    }

    void Begin(PlayerSpecies selected)
    {
        activeMode = DiveMode.Nursery;
        playerSpecies = selected;
        session.StartRound();
    }

    void BeginHighlighted()
    {
        if (selectedMode == DiveMode.Nursery)
        {
            Begin(highlightedSpecies);
            return;
        }
        activeMode = selectedMode;
        playerSpecies = highlightedSpecies;
        session.StartRound();
    }

    bool AdvanceRampageClock(float elapsed, float simulationStep)
    {
        if (rampage == null) return true;
        bool returned = rampage.Advance(elapsed);
        if (rampage.Outcome != RampageRound.Result.Playing)
        {
            session.EndRound(rampage.Outcome == RampageRound.Result.Won);
            return false;
        }
        if (returned) ResetPlayer();
        if (!rampage.Respawning) return true;
        MoveSchool(simulationStep);
        MaintainRivals(simulationStep);
        UpdateFood(simulationStep);
        return false;
    }

    void BeginRampageRespawn()
    {
        if (!rampage.Die()) return;
        heroRenderer.enabled = false;
        level = rampage.Stage;
        gut = damageTime = bitePunch = 0;
        nearFood = null;
        wholePrey = null;
        bite.Reset();
        SetJaw(heroRenderer, 0);
    }
    void Update(){
        plumePool.Advance(Time.time);
        audioMix.SetMix(1-cam.transform.position.y,Mathf.Abs(player.Pace),health*100/PlayerProfile.playerHealth,mode!=Mode.Dive);
        if(mode==Mode.Title){UpdateSpeciesPreview();return;}
        if(Input.GetKeyDown(KeyCode.Escape)){session.TogglePause();return;}
        if(mode!=Mode.Dive)return;
        float dt=Mathf.Min(Time.deltaTime,.05f);if(dt<=0)return;
        freshStartTime = Mathf.Max(0, freshStartTime - Time.deltaTime);
        firstMealHintTime = Mathf.Max(0, firstMealHintTime - Time.deltaTime);
        firstMealFeedback = Mathf.Max(0, firstMealFeedback - Time.deltaTime);
        if (!AdvanceRampageClock(Time.deltaTime, dt)) return;
        ouch-=dt;cooldown-=dt;damageTime-=dt;
        bite.Recover(dt);
        player.Look(Input.GetAxisRaw("Mouse X"), Input.GetAxisRaw("Mouse Y"), dt);
        float input=Input.GetKey(KeyCode.W)?1:Input.GetKey(KeyCode.S)?-.5f:0;
        bool sprint=input>0&&Input.GetKey(KeyCode.LeftShift)&&stamina>1;
        float staminaRate=sprint?-20:bite.Active||bite.Recovery>0?0:12;
        stamina=Mathf.Clamp(stamina+staminaRate*dt,0,100);
        player.SpeedMultiplier = rampage?.SpeedMultiplier ?? 1;
        player.Accelerate(input, sprint, dt);
        TryStartBite(Input.GetMouseButtonDown(0));
        player.Swim(bite.Lunge, dt);
        bitePunch=Mathf.MoveTowards(bitePunch,0,dt*5);
        chaseCamera.Follow(hero, BiteResolver.Mouth(hero, PlayerProfile), bitePunch, 1 - Mathf.Exp(-dt * 9));
        AdvanceDigestion(dt,sprint);
        if (rampage?.Outcome == RampageRound.Result.Won)
        {
            session.EndRound(true);
            return;
        }
        MoveSchool(dt);
        if (rampage != null && health <= 0)
        {
            if (rampage.FreeSwim)
            {
                session.StartRound();
                freshStartTime = 2.5f;
            }
            else BeginRampageRespawn();
            return;
        }
        MaintainRivals(dt);
        if (rampage?.FreeSwim == true) RefillPrey(dt);
        UpdateBite(dt);
        UpdateFood(dt);
        SelectMeal();
        if(!bite.Active&&Input.GetMouseButton(1)&&cooldown<=0)Eat();
        if (rampage != null)
        {
            UpdateShelterVisit();
            return;
        }
        UpdateFirstGoal();
        if(health<=0)session.EndRound(false);
        else if(RaisesBrood)UpdateBrood(dt,Input.GetKeyDown(KeyCode.F));
        else UpdateDen(dt);
    }
    void UpdateShelterVisit()
    {
        if (FreeSwimClownfish && firstMealComplete && !returnedToShelter && InShelter)
            returnedToShelter = true;
    }

    void AdvanceDigestion(float dt,bool sprint){
        float rate = rampage?.DigestionRate ?? PlayerProfile.digestionPerSecond;
        float digest=Mathf.Min(gut,dt*rate*(sprint?.5f:1));
        gut-=digest;health=Mathf.Min(PlayerProfile.playerHealth,health+digest*11);
        if (rampage != null)
        {
            int previousStage = rampage.Stage;
            rampage.Digest(digest);
            level = rampage.Stage;
            player.Grow(PlayerProfile.SizeAtNutrition(RampageSizeNutrition) * rampage.ExtraSizeMultiplier);
            if (level > previousStage) audioMix.PlayGrowth();
            return;
        }
        digested+=digest;
        player.Grow(PlayerProfile.SizeAtNutrition(digested));
        if(level<(RaisesBrood?2:3)&&digested>=GrowthThreshold){
            level++;
            audioMix.PlayGrowth();
        }
    }
    void TryStartBite(bool pressed)
    {
        if (pressed && cooldown <= 0) bite.TryStart(ref stamina, BiteResolver.Mouth(hero, PlayerProfile));
    }
    void UpdateSpeciesPreview(){
        if(Input.GetKeyDown(KeyCode.UpArrow)||Input.GetKeyDown(KeyCode.DownArrow))
            highlightedSpecies=highlightedSpecies==PlayerSpecies.Clownfish?PlayerSpecies.Grouper:PlayerSpecies.Clownfish;
        if(Input.GetKeyDown(KeyCode.Return)){BeginHighlighted();return;}
        SpeciesDefinition preview = species[(int)highlightedSpecies];
        player.Preview(StartPoint + new Vector3(.26f, 0, .05f), models[preview.prototypeMesh],
            preview.previewScale, Time.unscaledTime);
        DressHero(preview);
        chaseCamera.ShowPreview(hero.position);
    }
    void ClearBrood(){
        foreach (Transform child in brood) fishModels.Release(child);
        brood.Clear();
    }
    void DropForage(){
        int index=forageIndex++;
        float angle=index*2.39996f;
        float distance=RaisesBrood?2.15f+(index%4)*.75f:2.2f+((index+1)%6)*.70f;
        Vector3 source=RaisesBrood?(index%2!=0?reserveNest:NestPoint):StartPoint;
        Vector3 spot=source+new Vector3(Mathf.Cos(angle)*distance,RaisesBrood?.15f:-.35f,Mathf.Sin(angle)*distance);
        food.Drop(LagoonWorld.FindOpenWater(spot,.25f),FoodKind.Plankton);
    }
    void UpdateFood(float dt){
        int forage = food.Advance(dt);
        forageTime-=dt;
        if(forageTime<=0&&forage<8){DropForage();forageTime=6;}
    }
    void UpdateFirstGoal(){
        if(firstGoal==FirstGoal.ReturnToShelter&&(NearNursery(NestPoint,.9f)||NearNursery(reserveNest,.9f)))
            firstGoal=FirstGoal.Complete;
        if(firstCatch==null)return;
        if(firstGoal==FirstGoal.ScavengeCatch&&firstCatch.portions<=0&&!food.HasPieceFrom(firstCatch)){
            firstCatch=null;
            firstGoal=FirstGoal.FindFood;
        }else if(firstGoal==FirstGoal.ContestCatch&&(firstCatch.portions<=0||ReachedHideout())){
            firstCatch=null;
            firstGoal=FirstGoal.Complete;
        }
    }
    bool ReachedHideout(){
        if((hero.position-hideout).sqrMagnitude>4)return false;
        return scavenger==null||scavenger.Dead||LagoonWorld.BlocksSight(scavenger.model.position,hero.position);
    }
    void UpdateDen(float dt){
        if(level>=2&&(hero.position-OuterSchool).sqrMagnitude<16)visitedOuterSchool=true;
        if(level!=3)return;
        bool inDen=(hero.position-denPoint).sqrMagnitude<=DenRadius*DenRadius
            &&!LagoonWorld.BlocksSight(hero.position,denPoint);
        if(!inDen||(!denGuard.Dead&&!guardRetreated)){
            denHoldTime=0;
            return;
        }
        foreach(Animal rival in school){
            if(rival.Dead||!Carnivore(rival.profile)||(rival==denGuard&&guardRetreated))continue;
            if((rival.model.position-denPoint).sqrMagnitude<=DenRadius*DenRadius
                &&!LagoonWorld.BlocksSight(rival.model.position,denPoint)){
                denHoldTime=0;
                return;
            }
        }
        denHoldTime+=dt;
        if(denHoldTime>=DenHoldRequired){
            level=4;
            audioMix.PlayGrowth();
            session.EndRound(true);
        }
    }
    Vector3 EggPosition(int index){
        float angle=index*Mathf.PI*2/3;
        return activeNest+new Vector3(Mathf.Cos(angle)*.22f,0,Mathf.Sin(angle)*.22f);
    }
    void UpdateBrood(float dt,bool tend){
        if(nest==Nest.Eggs||nest==Nest.Fry){
            bool exposed=IsNestThreatened(activeNest)&&!NearNursery(activeNest,ShelterRadius);
            if(exposed&&!nestUnderThreat)audioMix.PlayRivalCue();
            nestUnderThreat=exposed;
            nestExposure=Mathf.MoveTowards(nestExposure,exposed?NestExposureLimit:0,dt);
            if(nestExposure>=NestExposureLimit){
                ClearBrood();
                nest=Nest.Empty;
                level=2;
                broodFed=0;
                nestExposure=eggTime=0;
                nestUnderThreat=false;
                return;
            }
        }
        if(nest==Nest.Eggs){
            if(!nestUnderThreat)eggTime-=dt;
            if(eggTime<=0){
                ClearBrood();
                for(int i=0;i<3;i++){
                    int prototype = species[(int)PlayerSpecies.Clownfish].prototypeMesh;
                    brood.Add(fishModels.Rent("Clownfish fry", models[prototype], EggPosition(i), .17f,
                        modelMaterials[prototype]));
                }
                nest=Nest.Fry;level=3;audioMix.PlayNestCue();
            }
        }
        if(nest==Nest.Fry||nest==Nest.Complete){
            for(int i=0;i<brood.Count;i++){
                Transform fry=brood[i];
                float phase=Time.time*1.35f+i*Mathf.PI*2/3;
                float radius=i<broodFed?.92f:.66f;
                fry.position=activeNest+new Vector3(Mathf.Cos(phase)*radius,.15f+.10f*Mathf.Sin(phase*1.5f),Mathf.Sin(phase)*radius);
                fry.rotation=Quaternion.LookRotation(new Vector3(-Mathf.Sin(phase),0,Mathf.Cos(phase)));
            }
        }
        if(level<2||nest==Nest.Complete||!tend)return;
        if(nest==Nest.Empty){
            if(NearNursery(NestPoint,2.15f)&&!IsNestThreatened(NestPoint))activeNest=NestPoint;
            else if(NearNursery(reserveNest,2.15f)&&!IsNestThreatened(reserveNest))activeNest=reserveNest;
            else return;
            for(int i=0;i<3;i++){
                brood.Add(fishModels.Rent("Clownfish egg", eggMesh, EggPosition(i)));
            }
            nest=Nest.Eggs;eggTime=HatchDuration;audioMix.PlayNestCue();
        }else if(nest==Nest.Fry){
            if(provisions==0||!NearNursery(activeNest,ShelterRadius))return;
            provisions--;
            brood[broodFed++].localScale=Vector3.one*.29f;
            audioMix.PlayNestCue();
            if(broodFed==brood.Count){nest=Nest.Complete;level=4;session.EndRound(true);}
        }
    }
    // PlayerController swaps the hero mesh; this keeps its materials in step with that mesh.
    void DressHero(SpeciesDefinition profile){
        heroRenderer.sharedMaterials=modelMaterials[profile.prototypeMesh];
    }
    void SetJaw(MeshRenderer renderer,float opening){
        jawPose.SetFloat(JawOpen,opening);
        renderer.SetPropertyBlock(jawPose);
    }
    Animal FindBiteContact(Vector3 previous,Vector3 current,out Vector3 contact){
        Animal closest=null;float best=float.PositiveInfinity;contact=Vector3.zero;
        foreach(var animal in school){
            if(animal.Dead&&(!PlayerProfile.Eats(FoodKind.Flesh)||animal.portions<=0||animal.profile.swallowAfterDeath))continue;
            if(!BiteResolver.TryGetBiteContact(hero,PlayerProfile,previous,current,animal.model,animal.profile,out float distance,out Vector3 point)
                ||distance>=best)continue;
            best=distance;closest=animal;contact=point;
        }
        return closest;
    }
    void UpdateBite(float dt)
    {
        if (!bite.Active) return;
        if (bite.Advance(dt, BiteResolver.Mouth(hero, PlayerProfile), biteContact)) sound.PlayOneShot(whiff, .58f);
        SetJaw(heroRenderer, bite.Opening);
    }

    bool TryBiteTarget(Vector3 previous, Vector3 current)
    {
        Animal hit = FindBiteContact(previous, current, out Vector3 contact);
        if (hit == null) return false;
        bitePunch = 1;
        Bite(hit, contact);
        return true;
    }
    bool CanSwallow(Animal prey, out float distanceSquared) => FoodSystem.CanSwallow(hero, PlayerProfile,
        prey.model, prey.profile, level, prey.Dead, prey.portions, out distanceSquared);

    static bool Carnivore(SpeciesDefinition profile) =>
        profile.behaviour == Behaviour.Sentinel || profile.behaviour == Behaviour.Hunter;

    void SelectMeal()
    {
        nearFood = food.FindNear(hero, PlayerProfile);
        wholePrey = null;
        if (nearFood != null || !PlayerProfile.Eats(FoodKind.Flesh)) return;
        float best = float.PositiveInfinity;
        foreach (Animal prey in school)
        {
            if (!CanSwallow(prey, out float distance) || distance >= best) continue;
            best = distance;
            wholePrey = prey;
        }
    }
    void Bite(Animal a,Vector3 contact){
        sound.PlayOneShot(snap);
        a.recoil=hero.forward*(a.Dead?.55f:1.15f)/Mathf.Max(a.model.localScale.x,.65f);
        if(a.Dead){
            if (!food.TryTear(a.model, a, ref a.portions, contact + Vector3.up * .12f)) return;
            if(a.portions==0)Remove(a);
            return;
        }
        int strength = Mathf.RoundToInt(PlayerProfile.BiteDamageAtStage(level) * (rampage?.DamageMultiplier ?? 1));
        biteDamage=Mathf.Min(a.hp,strength);
        Strike(a,biteDamage);
        if (FreeSwimHind && a.profile.behaviour == Behaviour.Schooling && !a.profile.swallowAfterDeath)
        {
            schoolAlarmOrigin = a.model.position;
            schoolAlarmTime = 2.75f;
            if (a.Dead && a.portions > 0)
            {
                freeSwimCatch = a;
                catchRival = null;
            }
        }
        if (rampage?.FreeSwim == true) a.playerThreat = rampageRules.retaliationSeconds;
        hitLocation=contact;
        damageTime=DamageDuration;
        Blood(contact);
        if(a.Dead){
            kills++;
            if(rampage==null&&!RaisesBrood&&!a.profile.swallowAfterDeath&&firstGoal==FirstGoal.FindFood){
                firstCatch=a;firstGoal=FirstGoal.ScavengeCatch;
            }
        }
        if(a==denGuard&&!a.Dead&&level>=3&&a.hp<=60&&!guardRetreated){
            guardRetreated=true;
            a.windup=0;
            a.opponent=null;
            SetJaw(a.renderer,0);
            audioMix.PlayRivalCue();
        }
    }
    void Strike(Animal victim,int damage){
        victim.hp-=damage;victim.fear=5;
        if(!victim.Dead)return;
        victim.windup=0;victim.opponent=null;victim.carcassLife=85;SetJaw(victim.renderer,0);
    }
    void Blood(Vector3 position) => plumePool.Emit(position);

    void Remove(Animal animal)
    {
        if (!school.Remove(animal)) return;
        ReleaseAnimal(animal);
        if (wholePrey == animal) wholePrey = null;
    }

    void ReleaseAnimal(Animal animal)
    {
        animal.removed = true;
        animal.portions = 0;
        fishModels.Release(animal.model);
    }

    float SelectedMealAmount => nearFood != null ? FoodSystem.PortionAmount : wholePrey != null
        ? wholePrey.profile.wholePreyNutrition : 0;
    void Eat()
    {
        Morsel meal = nearFood;
        if (meal != null)
        {
            if (!food.TryEat(hero, PlayerProfile, meal, ref gut)) return;
            nearFood = null;
        }
        else
        {
            if (wholePrey == null || !school.Contains(wholePrey) || !CanSwallow(wholePrey, out _)
                || !FoodSystem.TryStore(SelectedMealAmount, ref gut)) return;
            if (!wholePrey.Dead) kills++;
            Remove(wholePrey);
        }
        cooldown = .35f;
        sound.PlayOneShot(swallow);
        if (rampage?.FreeSwim == true && !firstMealComplete)
        {
            firstMealComplete = true;
            firstMealFeedback = 2.4f;
        }
        if (rampage != null)
        {
            rampage.RegisterMeal();
            return;
        }
        if(firstGoal==FirstGoal.FindFood&&RaisesBrood){
            firstGoal=FirstGoal.ReturnToShelter;
        }else if(firstGoal==FirstGoal.ScavengeCatch&&meal!=null&&ReferenceEquals(meal.Source,firstCatch)){
            firstGoal=FirstGoal.ContestCatch;
        }else if(RaisesBrood&&level>=2&&nest!=Nest.Complete){
            provisions=Mathf.Min(3,provisions+1);
        }
    }
    Animal FindOpponent(Animal hunter,Vector3 position,float playerDistance){
        Animal opponent=null;
        float best=playerDistance;
        foreach(Animal other in school){
            if(other==hunter||other.Dead)continue;
            bool rival=Carnivore(other.profile);
            if(!rival&&(hunter.profile.behaviour!=Behaviour.Hunter||other.profile.behaviour!=Behaviour.Schooling))continue;
            float distance=Vector3.Distance(position,other.model.position);
            float score=rival?distance*.78f:distance*1.4f;
            if(distance>(rival?10f:4.4f)||score>=best||LagoonWorld.BlocksSight(position,other.model.position))continue;
            best=score;opponent=other;
        }
        return opponent;
    }
    void MaintainRivals(float dt){
        rivalTime-=dt;
        if(rivalTime>0)return;
        rivalTime=15;
        int hunters=0;
        foreach(Animal animal in school)if(animal.profile.behaviour==Behaviour.Hunter&&!animal.Dead)hunters++;
        if(hunters<2)Spawn(3,new Vector3(hunters==0?-8:4,-4.8f,24));
    }
    void RefillPrey(float dt)
    {
        preyRefillTime -= dt;
        if (preyRefillTime > 0) return;
        preyRefillTime = rampageRules.preyRefillSeconds;

        SpeciesDefinition prey = species[0];
        int livingPrey = 0;
        foreach (Animal fish in school)
            if (!fish.Dead && (fish.profile == prey || fish.profile == juvenileChromis)) livingPrey++;
        if (livingPrey >= rampageRules.preyRefillFloor) return;

        Vector3 origin = hero.position;
        for (int attempt = 0; attempt < 12; attempt++)
        {
            float angle = Random.Range(0, Mathf.PI * 2);
            float distance = Random.Range(13f, 21f);
            float x = Mathf.Clamp(origin.x + Mathf.Cos(angle) * distance, -37, 37);
            float z = Mathf.Clamp(origin.z + Mathf.Sin(angle) * distance, -37, 37);
            float y = Mathf.Clamp(origin.y + Random.Range(-1.5f, 1.5f), LagoonWorld.Bed(x, z) + 1.2f, -1.1f);
            var candidate = new Vector3(x, y, z);
            if ((candidate - origin).sqrMagnitude < 12 * 12 || IsNearCameraView(candidate)) continue;
            if (!LagoonWorld.CanFit(candidate, Vector3.forward, prey.spawnScale)) continue;
            Spawn(0, candidate);
            return;
        }
    }

    bool IsNearCameraView(Vector3 position)
    {
        Vector3 point = cam.WorldToViewportPoint(position);
        return point.z > 0 && point.x >= -.15f && point.x <= 1.15f
            && point.y >= -.15f && point.y <= 1.15f;
    }

    bool CanTargetPlayer(Animal animal) => rampage?.FreeSwim != true || animal.playerThreat > 0;

    bool StartledByCatch(Animal animal, Vector3 position) =>
        schoolAlarmTime > 0 && animal.profile.behaviour == Behaviour.Schooling
        && (position - schoolAlarmOrigin).sqrMagnitude < 3.25f * 3.25f
        && !LagoonWorld.BlocksSight(schoolAlarmOrigin, position);

    void MoveSchool(float dt){
        schoolAlarmTime = Mathf.Max(0, schoolAlarmTime - dt);
        catchRival = null;
        float closestCatchRival = float.PositiveInfinity;
        bool protectedAtNursery = ProtectedFromPredators;
        pursuingShelterThreat = null;
        float closestPursuer = float.PositiveInfinity;
        foreach(Animal animal in school){
            Transform fish=animal.model;
            SpeciesDefinition profile = animal.profile;
            bool hunter = profile.behaviour == Behaviour.Hunter;
            Vector3 position=fish.position;
            Vector3 recoil=animal.recoil*dt;
            animal.recoil*=Mathf.Exp(-8*dt);
            if(animal.Dead){
                animal.carcassLife-=dt;
                if(animal.carcassLife<=0){animal.portions=0;continue;}
                Vector3 sink=position+recoil+Vector3.down*(.25f*dt);
                fish.position=LagoonWorld.Swim(position,sink,fish.forward,fish.localScale.x);
                Quaternion rest=Quaternion.Slerp(fish.rotation,Quaternion.Euler(0,fish.eulerAngles.y,83),dt*3);
                if(LagoonWorld.CanFit(fish.position,rest*Vector3.forward,fish.localScale.x))fish.rotation=rest;
                continue;
            }
            animal.timer-=dt;animal.fear-=dt;animal.playerThreat-=dt;
            animal.gut = Mathf.Max(0, animal.gut - dt * profile.digestionPerSecond);
            Vector3 toPlayer=hero.position-position;
            float playerDistance=toPlayer.magnitude;
            bool isGuard=animal==denGuard;
            bool retreating=isGuard&&guardRetreated;
            bool defending=isGuard&&(hero.position-denPoint).sqrMagnitude<42
                &&(position-denPoint).sqrMagnitude<64;
            bool chasingCatch=animal==scavenger&&!RaisesBrood&&firstCatch!=null&&firstCatch.portions>0
                &&(firstGoal==FirstGoal.ScavengeCatch||firstGoal==FirstGoal.ContestCatch)
                &&(firstCatch.model.position-position).sqrMagnitude<225;
            bool nurseryHunter=rampage==null&&RaisesBrood&&animal==scavenger;
            bool nestRaid=nurseryHunter&&(nest==Nest.Eggs||nest==Nest.Fry)&&!NearNursery(activeNest,ShelterRadius)
                &&(position-activeNest).sqrMagnitude<144;
            float playerRange=hunter?8:profile.behaviour==Behaviour.Sentinel&&(animal.fear>0||!RaisesBrood)?5.5f:0;
            if(nurseryHunter&&firstGoal==FirstGoal.FindFood)playerRange=0;
            if(chasingCatch||nestRaid)playerRange=3.6f;
            bool attacksPlayer=CanTargetPlayer(animal)&&!protectedAtNursery&&!retreating&&(!isGuard||defending)
                &&playerDistance<playerRange&&!LagoonWorld.BlocksSight(position,hero.position);
            Animal opponent=Carnivore(profile)&&!isGuard&&!chasingCatch&&!nurseryHunter
                ?FindOpponent(animal,position,attacksPlayer?playerDistance:float.PositiveInfinity):null;
            bool scavenges = hunter && profile.diet != FoodKind.None && !isGuard && !attacksPlayer && !nurseryHunter;
            Animal carcass=null;
            if(scavenges && profile.Eats(FoodKind.Flesh)){
                carcass=chasingCatch?firstCatch:FindCarcass(position);
            }
            if(nurseryHunter){
                if(attacksPlayer&&!clownfishWarned){
                    clownfishWarned=true;
                    audioMix.PlayRivalCue();
                }else if(playerDistance>9f||protectedAtNursery)clownfishWarned=false;
            }
            if(chasingCatch&&!heardScavenger&&playerDistance<=8.5f&&!LagoonWorld.BlocksSight(position,hero.position)){
                heardScavenger=true;
                audioMix.PlayRivalCue();
            }
            if (carcass != null)
            {
                opponent = null;
                if (carcass == freeSwimCatch)
                {
                    float distance = (carcass.model.position - position).sqrMagnitude;
                    if (distance < closestCatchRival)
                    {
                        catchRival = animal;
                        closestCatchRival = distance;
                    }
                }
            }
            if(opponent!=null)attacksPlayer=false;
            if (FreeSwimClownfish && attacksPlayer && playerDistance < closestPursuer)
            {
                pursuingShelterThreat = animal;
                closestPursuer = playerDistance;
            }
            bool attacking=attacksPlayer||opponent!=null;
            float phase=Time.time*.37f+animal.phase;
            Vector3 roam=animal.home+new Vector3(Mathf.Sin(phase)*2,Mathf.Sin(phase*.7f)*.42f,Mathf.Cos(phase)*2);
            bool scattering=RaisesBrood&&profile.behaviour==Behaviour.Schooling&&scavenger!=null&&!scavenger.Dead
                &&(position-scavenger.model.position).sqrMagnitude<9;
            bool startledByCatch = StartledByCatch(animal, position);
            Vector3 direction=retreating?denPoint+new Vector3(-10,1,6)-position
                :carcass!=null?carcass.model.position-position:opponent!=null?opponent.model.position-position:attacksPlayer?toPlayer:
                nestRaid?activeNest-position:scattering?position-scavenger.model.position:
                startledByCatch?position-schoolAlarmOrigin:
                !Carnivore(profile)&&(animal.fear>0||playerDistance<2.1f)?-toPlayer:roam-position;
            if(direction.sqrMagnitude>.001f){
                Quaternion nextTurn=Quaternion.RotateTowards(fish.rotation,Quaternion.LookRotation(direction),dt*profile.npcTurnSpeed);
                if(LagoonWorld.CanFit(position,nextTurn*Vector3.forward,fish.localScale.x))fish.rotation=nextTurn;
            }
            float speed=retreating?(direction.sqrMagnitude>1?3.6f:0)
                :attacking?profile.npcChaseSpeed:carcass!=null?profile.npcScavengeSpeed:nestRaid?(direction.sqrMagnitude>3?1.9f:0)
                :animal.fear>0||scattering||startledByCatch?profile.npcFleeSpeed:profile.npcSwimSpeed;
            Vector3 moved=LagoonWorld.Swim(position,position+recoil+fish.forward*(speed*dt),fish.forward,fish.localScale.x);
            if((moved-position).sqrMagnitude<.09f*speed*speed*dt*dt){
                Vector3 flank=(fish.right*(Mathf.Sin(animal.phase)>0?1:-1)+Vector3.up*.55f).normalized;
                moved=LagoonWorld.Swim(position,position+flank*(speed*.8f*dt),fish.forward,fish.localScale.x);
            }
            fish.position=moved;
            if(retreating)continue;
            if (scavenges && opponent == null && animal.windup <= 0 && animal.timer <= 0)
                Scavenge(animal, carcass);
            AdvancePredatorBite(animal,attacksPlayer,opponent,protectedAtNursery,dt);
        }
        for(int i=school.Count-1;i>=0;i--)
            if(school[i].Dead&&school[i].portions<=0)Remove(school[i]);
    }
    void Scavenge(Animal scavenger, Animal carcass)
    {
        Transform fish = scavenger.model;
        SpeciesDefinition profile = scavenger.profile;
        bool ate;
        if (carcass == null)
        {
            ate = food.TryEat(fish, profile, food.FindNear(fish, profile), ref scavenger.gut);
        }
        else if (carcass.profile.swallowAfterDeath)
        {
            ate = FoodSystem.CanSwallow(fish, profile, carcass.model, carcass.profile, 1, carcass.Dead, carcass.portions, out _)
                && FoodSystem.TryStore(carcass.profile.wholePreyNutrition, ref scavenger.gut);
            if (ate) carcass.portions = 0;
        }
        else
        {
            Vector3 mouth = BiteResolver.Mouth(fish, profile);
            ate = profile.Eats(FoodKind.Flesh)
                && BiteResolver.TryGetBiteContact(fish, profile, mouth, mouth, carcass.model, carcass.profile, out _, out _)
                && FoodSystem.TryEatCarcassPortion(carcass.model, ref carcass.portions, ref scavenger.gut);
        }
        if (ate) scavenger.timer = 1.25f;
    }

    Animal FindCarcass(Vector3 position){
        Animal nearest=null;float best=11*11;
        foreach(Animal candidate in school){
            if(!candidate.Dead||candidate.portions<=0)continue;
            Vector3 location=candidate.model.position;
            float distance=(location-position).sqrMagnitude;
            if(distance>=best||LagoonWorld.BlocksSight(position,location))continue;
            best=distance;nearest=candidate;
        }
        return nearest;
    }
    void AdvancePredatorBite(Animal hunter,bool attacksPlayer,Animal opponent,bool protectedAtNursery,float dt){
        Transform fish=hunter.model;
        if(hunter.windup>0){
            hunter.windup-=dt;
            SetJaw(hunter.renderer,hunter.windup>0?Mathf.SmoothStep(0,1,1-hunter.windup/.24f):0);
            if(hunter.windup>0)return;
            if(hunter.aimingAtPlayer){
                Vector3 mouth=BiteResolver.Mouth(fish, hunter.profile);
                if(!protectedAtNursery&&BiteResolver.TryGetBiteContact(fish,hunter.profile,mouth,mouth,hero,PlayerProfile,out _,out _)){
                    health-=hunter.profile.damageToPlayer;ouch=.55f;sound.PlayOneShot(snap,.49f);
                }
            }else if(hunter.opponent!=null&&!hunter.opponent.Dead&&hunter.opponent.model){
                Animal victim=hunter.opponent;
                Vector3 mouth=BiteResolver.Mouth(fish, hunter.profile);
                if(BiteResolver.TryGetBiteContact(fish,hunter.profile,mouth,mouth,victim.model,victim.profile,out _,out Vector3 contact)){
                    victim.recoil=fish.forward*.82f/Mathf.Max(victim.model.localScale.x,.65f);
                    Strike(victim,hunter.profile.damageToFish);
                    if((contact-hero.position).sqrMagnitude<225)Blood(contact);
                }
            }
            hunter.opponent=null;
            return;
        }
        if(hunter.timer>0||(!attacksPlayer&&opponent==null))return;
        Transform aimedAt=attacksPlayer?hero:opponent.model;
        Vector3 delta=aimedAt.position-fish.position;
        float biteRange=1.12f*fish.localScale.x+.65f*aimedAt.localScale.x;
        if(delta.sqrMagnitude>biteRange*biteRange||Vector3.Dot(fish.forward,delta.normalized)<.56f)return;
        hunter.aimingAtPlayer=attacksPlayer;hunter.opponent=opponent;
        hunter.windup=.24f;hunter.timer=1.25f;
    }
    void OnDestroy(){
        if (fishModels != null)
        {
            foreach (Animal animal in school) ReleaseAnimal(animal);
            school.Clear();
            ClearBrood();
            fishModels.Dispose();
        }
        food?.Dispose();
        plumePool?.Dispose();
        ReleasePresentation();
    }
}

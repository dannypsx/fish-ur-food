using System.Collections.Generic;
using UnityEngine;
using System;
using FoodKind = SpeciesDefinition.Food;
using Behaviour = SpeciesDefinition.Behaviour;
using Mode = GameSession.State;
using Morsel = FoodSystem.Piece;
using Random = UnityEngine.Random;

public sealed class Dive : MonoBehaviour {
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
    // Hand-made models in Resources/Creatures/<id>, indexed like models[]; others keep ReefMesh.Fish().
    static readonly string[] creatureArt={null,"amphiprion_ocellaris",null,null};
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
    Mode mode => session.Current;
    enum PlayerSpecies{Clownfish=1,Grouper=3}
    PlayerSpecies playerSpecies=PlayerSpecies.Clownfish;
    PlayerSpecies highlightedSpecies=PlayerSpecies.Clownfish;
    bool RaisesBrood=>playerSpecies==PlayerSpecies.Clownfish;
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
    bool InShelter=>NearNursery(NestPoint,ShelterRadius)||NearNursery(reserveNest,ShelterRadius);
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
            modelMaterials[prototype]);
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
        if (rampage != null) return;
        UpdateFirstGoal();
        if(health<=0)session.EndRound(false);
        else if(RaisesBrood)UpdateBrood(dt,Input.GetKeyDown(KeyCode.F));
        else UpdateDen(dt);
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

    void MoveSchool(float dt){
        bool protectedAtNursery = rampage?.Protected ?? (RaisesBrood && InShelter);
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
            if(carcass!=null)opponent=null;
            if(opponent!=null)attacksPlayer=false;
            bool attacking=attacksPlayer||opponent!=null;
            float phase=Time.time*.37f+animal.phase;
            Vector3 roam=animal.home+new Vector3(Mathf.Sin(phase)*2,Mathf.Sin(phase*.7f)*.42f,Mathf.Cos(phase)*2);
            bool scattering=RaisesBrood&&profile.behaviour==Behaviour.Schooling&&scavenger!=null&&!scavenger.Dead
                &&(position-scavenger.model.position).sqrMagnitude<9;
            Vector3 direction=retreating?denPoint+new Vector3(-10,1,6)-position
                :carcass!=null?carcass.model.position-position:opponent!=null?opponent.model.position-position:attacksPlayer?toPlayer:
                nestRaid?activeNest-position:scattering?position-scavenger.model.position:
                !Carnivore(profile)&&(animal.fear>0||playerDistance<2.1f)?-toPlayer:roam-position;
            if(direction.sqrMagnitude>.001f){
                Quaternion nextTurn=Quaternion.RotateTowards(fish.rotation,Quaternion.LookRotation(direction),dt*profile.npcTurnSpeed);
                if(LagoonWorld.CanFit(position,nextTurn*Vector3.forward,fish.localScale.x))fish.rotation=nextTurn;
            }
            float speed=retreating?(direction.sqrMagnitude>1?3.6f:0)
                :attacking?profile.npcChaseSpeed:carcass!=null?profile.npcScavengeSpeed:nestRaid?(direction.sqrMagnitude>3?1.9f:0)
                :animal.fear>0||scattering?profile.npcFleeSpeed:profile.npcSwimSpeed;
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
    readonly Dictionary<int,GUIStyle> labelStyles=new Dictionary<int,GUIStyle>();
    GUIStyle Font(int size,Color color,bool bold){
        int key=size*2+(bold?1:0);
        if(!labelStyles.TryGetValue(key,out GUIStyle style)){
            style=new GUIStyle(GUI.skin.label){fontSize=size,fontStyle=bold?FontStyle.Bold:FontStyle.Normal,
                padding=new RectOffset(0,0,0,0),alignment=TextAnchor.MiddleLeft};
            labelStyles.Add(key,style);
        }
        style.normal.textColor=color;
        return style;
    }
    void Text(float x,float y,float w,float h,string val,int size,Color c,bool bold=false){GUI.Label(new Rect(x,y,w,h),val,Font(size,c,bold));}
    void Fill(Rect r,Color c){GUI.color=c;GUI.DrawTexture(r,Texture2D.whiteTexture);GUI.color=Color.white;}
    void DrawBiteFeedback(float width,float height){
        if(!bite.Active&&damageTime<=0)return;

        if(bite.Active){
            Vector3 position=BiteResolver.Mouth(hero, PlayerProfile)+hero.forward*(.12f*hero.localScale.x);
            Vector3 point=cam.WorldToViewportPoint(position);
            if(point.z>0){
                var centre=new Vector2(point.x*width,(1-point.y)*height);
                float open=bite.Elapsed<BiteResolver.Windup?Mathf.SmoothStep(0,1,bite.Elapsed/BiteResolver.Windup)
                    :1-Mathf.SmoothStep(0,1,(bite.Elapsed-BiteResolver.Windup)/.12f);
                float fade=1-Mathf.SmoothStep(0,1,(bite.Elapsed-.27f)/.18f);
                Color enamel=bitePunch>0?Amber:Pale;
                enamel.a=fade*(bitePunch>0?1f:.68f);
                float spread=Mathf.Lerp(3,18,open);
                DrawTeeth(centre,spread,enamel);
            }
        }

        if(damageTime<=0)return;
        float progress=1-damageTime/DamageDuration;
        Vector3 hit=cam.WorldToViewportPoint(hitLocation);
        if(hit.z<=0||hit.x<0||hit.x>1||hit.y<0||hit.y>1)return;
        float x=hit.x*width+16, y=(1-hit.y)*height-24-progress*32;
        float fadeOut=Mathf.SmoothStep(0,1,damageTime/.23f);
        Color damage=Amber;
        damage.a=fadeOut;
        Color shadow=new Color(.016f,.045f,.056f,.92f*fadeOut);
        int size=24+Mathf.RoundToInt(7*(1-Mathf.SmoothStep(0,1,progress/.35f)));
        string amount=biteDamage.ToString();
        Text(x+1.5f,y+2,70,36,amount,size,shadow,true);
        Text(x,y,70,36,amount,size,damage,true);
    }

    Texture2D tooth;
    void DrawTeeth(Vector2 centre,float spread,Color color){
        if(!tooth){
            const int size=48;
            tooth=new Texture2D(size,size,TextureFormat.RGBA32,false);
            tooth.name="Bite enamel mask";
            tooth.wrapMode=TextureWrapMode.Clamp;
            var pixels=new Color[size*size];
            for(int y=0;y<size;y++){
                float height=(y+.5f)/size;
                float halfWidth=Mathf.Lerp(.07f,.44f,Mathf.Pow(height,.72f));
                float top=Mathf.InverseLerp(1,.86f,height);
                for(int x=0;x<size;x++){
                    float edge=halfWidth-Mathf.Abs((x+.5f)/size-.5f);
                    pixels[y*size+x]=new Color(1,1,1,Mathf.Clamp01(edge*size*.8f)*top);
                }
            }
            tooth.SetPixels(pixels);
            tooth.Apply(false,true);
        }
        for(int side=-1;side<=1;side+=2){
            Rect uv=side<0?new Rect(0,0,1,1):new Rect(0,1,1,-1);
            for(int i=-2;i<=2;i++){
                float x=centre.x+i*10+(side>0?3:0);
                float y=centre.y+side*(spread+5-Mathf.Abs(i)*1.6f);
                float length=Mathf.Abs(i)==2?12:9;
                Rect toothRect=new Rect(x-4.5f,y-length*.5f,9,length);
                GUI.color=new Color(.018f,.069f,.08f,color.a*.8f);
                GUI.DrawTextureWithTexCoords(new Rect(toothRect.x-1,toothRect.y,toothRect.width+2,toothRect.height+2),tooth,uv);
                GUI.color=color;
                GUI.DrawTextureWithTexCoords(toothRect,tooth,uv);
            }
        }
        GUI.color=Color.white;
    }

    void DrawObjectiveMarker(Vector3 location,float width,float height,Color color,bool waypoint=false){
        Vector3 point=cam.WorldToViewportPoint(location);
        bool obscured=LagoonWorld.BlocksSight(cam.transform.position,location);
        if(waypoint){
            if(point.z<=0){
                point.x=point.x>.5f?.08f:.92f;
                point.y=.50f;
            }
            point.x=Mathf.Clamp(point.x,.08f,.92f);
            point.y=Mathf.Clamp(point.y,.12f,.9f);
            if(obscured)color.a=.5f;
        }else if(point.z<=0||point.x<.02f||point.x>.98f||point.y<.06f||point.y>.96f||obscured)return;
        float x=point.x*width,y=(1-point.y)*height-13;
        Rounded(new Rect(x-4,y-3,8,8),DeepGlass,4);
        Rounded(new Rect(x-2,y-2,4,4),color,2);
    }
    static readonly Color DeepGlass=new Color(.024f,.065f,.077f,.94f);
    static readonly Color Pale=new Color(.91f,.98f,.96f);
    static readonly Color SoftText=new Color(.62f,.77f,.78f);
    static readonly Color Mint=new Color(.57f,1f,.79f);
    static readonly Color Amber=new Color(1f,.743f,.45f);
    Texture2D backdrop;

    void Rounded(Rect rect,Color color,float radius=12){
        GUI.DrawTexture(rect,Texture2D.whiteTexture,ScaleMode.StretchToFill,true,0,color,0,radius);
    }
    void Backdrop(float width,float height){
        if(!backdrop){
            backdrop=new Texture2D(64,1,TextureFormat.RGBA32,false);
            backdrop.wrapMode=TextureWrapMode.Clamp;
            for(int i=0;i<64;i++){
                float fade=1-Mathf.SmoothStep(0,1,i/63f);
                backdrop.SetPixel(i,0,new Color(.009f,.035f,.042f,fade*.99f));
            }
            backdrop.Apply(false,true);
        }
        Fill(new Rect(0,0,width*.38f,height),new Color(.009f,.035f,.042f,.99f));
        GUI.DrawTexture(new Rect(width*.38f,0,width*.30f,height),backdrop);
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
        if(backdrop)Destroy(backdrop);
        if(tooth)Destroy(tooth);
    }

    bool Action(Rect rect,string labelText,Color accent,bool primary){
        bool hover=rect.Contains(Event.current.mousePosition);
        Color bg=primary?Color.Lerp(accent,Color.white,hover?.20f:0)
            :hover?new Color(.18f,.33f,.34f):new Color(.10f,.21f,.23f);
        Rounded(rect,bg,9);
        Text(rect.x+17,rect.y,rect.width-34,rect.height,labelText,16,primary?DeepGlass:Pale,true);
        return GUI.Button(rect,GUIContent.none,GUIStyle.none);
    }
    void SpeciesCard(Rect rect,PlayerSpecies choice,string description,Color accent){
        bool active=highlightedSpecies==choice;
        bool hover=rect.Contains(Event.current.mousePosition);
        Rounded(rect,active?new Color(.18f,.34f,.34f):new Color(.11f,.21f,.23f),11);
        Rounded(new Rect(rect.x+1,rect.y+1,rect.width-2,rect.height-2),
                active?new Color(.067f,.143f,.155f):hover?new Color(.057f,.12f,.13f):DeepGlass,10);
        Rounded(new Rect(rect.x+13,rect.y+17,4,rect.height-34),active?accent:new Color(.22f,.36f,.36f),2);
        Text(rect.x+30,rect.y+11,rect.width-45,30,species[(int)choice].displayName,23,Pale,true);
        Text(rect.x+30,rect.y+44,rect.width-45,21,description,15,active?accent:SoftText);
        if(GUI.Button(rect,GUIContent.none,GUIStyle.none))highlightedSpecies=choice;
    }
    void DrawSpeciesPicker(float width,float height){
        Backdrop(width,height);
        const float x=46;
        float top=height*.135f,cardWidth=Mathf.Min(410,width*.42f);
        bool gold=highlightedSpecies==PlayerSpecies.Clownfish;
        Color speciesColor=gold?Mint:Amber;
        Text(x,top,cardWidth,26,"FISH UR FOOD",17,Mint,true);
        Text(x,top+32,cardWidth+60,67,"Choose your species",43,Pale,true);
        float modeWidth = (cardWidth - 16) / 3;
        if (Action(new Rect(x, top + 98, modeWidth, 32), "Free Swim", Mint, selectedMode == DiveMode.FreeSwim))
            selectedMode = DiveMode.FreeSwim;
        if (Action(new Rect(x + modeWidth + 8, top + 98, modeWidth, 32), "Timed", Mint, selectedMode == DiveMode.Timed))
            selectedMode = DiveMode.Timed;
        if (Action(new Rect(x + (modeWidth + 8) * 2, top + 98, modeWidth, 32), "Nursery", Mint, selectedMode == DiveMode.Nursery))
            selectedMode = DiveMode.Nursery;
        SpeciesCard(new Rect(x,top+144,cardWidth,79),PlayerSpecies.Clownfish,
            selectedMode == DiveMode.Nursery ? "Forage for plankton and raise a brood" : "Forage for plankton",Mint);
        SpeciesCard(new Rect(x,top+231,cardWidth,79),PlayerSpecies.Grouper,"Hunt fish and challenge other predators",Amber);
        if(Action(new Rect(x,top+325,cardWidth,49),"Dive as "+species[(int)highlightedSpecies].displayName+"   ›",speciesColor,true))
            BeginHighlighted();
        string goal = selectedMode == DiveMode.FreeSwim ? "Explore and grow at your own pace"
            : selectedMode == DiveMode.Timed ? "Reach stage 4 before the timer ends" : "↑  ↓   Select     •     Enter   Dive";
        Text(x,top+384,cardWidth,24,goal,14,SoftText);
        if (Action(new Rect(x, top + 421, 108, 32), "Exit", Mint, false)) Application.Quit();

        Rect detail=new Rect(width-358,height-114,321,79);
        Rounded(detail,new Color(.024f,.065f,.077f,.82f));
        Text(detail.x+16,detail.y+8,detail.width-32,34,species[(int)highlightedSpecies].displayName,25,Pale,true);
        Text(detail.x+16,detail.y+42,detail.width-32,25,gold?"Nursery forager":"Territorial reef predator",15,speciesColor);
    }
    void DrawPause(float width,float height){
        Backdrop(width,height);
        if (rampage != null)
        {
            DrawRampagePause(height);
            return;
        }
        float x=46,y=height*.24f;
        Color speciesColor=RaisesBrood?Mint:Amber;
        string heading=mode==Mode.Dead?"Dive ended":mode==Mode.Won?(RaisesBrood?"Brood raised":"Den claimed"):"Paused";
        Text(x,y,440,31,PlayerName,19,speciesColor,true);
        Text(x,y+37,520,74,heading,54,Pale,true);
        string summary=mode==Mode.Won?(RaisesBrood?"All three fry have been fed.":"You drove out or defeated the guard and held the den.")
            :"Stage "+level+"  •  Catches "+kills;
        Text(x,y+118,490,42,summary,18,SoftText);
        if(Action(new Rect(x,y+194,214,47),mode==Mode.Dead?"Try again":"Resume dive",speciesColor,true)){
            session.ResumeOrRetry();
        }
        if(Action(new Rect(x,y+254,214,45),"Choose species",speciesColor,false)){
            highlightedSpecies=playerSpecies;session.ShowSpeciesPicker();
        }
        if(mode==Mode.Paused){
            Text(x,y+321,505,27,"W / S   Swim     Shift   Sprint     LMB   Bite     RMB   Eat",15,SoftText);
            if(RaisesBrood){
                string hint=level<2?"Forage near cover. A scattered school can signal a hunter."
                    :nest==Nest.Empty?"F at either safe nursery to lay eggs."
                    :nest==Nest.Eggs?"Stay near the clutch if a hunter approaches."
                    :"Bring plankton back to the nest and press F to feed each fry.";
                Text(x,y+350,505,24,hint,15,SoftText);
            }
            else{
                string hint=level>=3?"Dislodge the guard. Hold the marked den clear for 12 seconds."
                    :firstGoal==FirstGoal.ContestCatch?"Stay with the catch or use the marked reef cover to break sight."
                    :level==2?"Feed at the farther school to grow large enough to claim a den."
                    :"Swallow tiny chromis whole. Bite larger catches to tear a piece.";
                Text(x,y+350,505,24,hint,15,SoftText);
            }
        }
    }
    void DrawRampagePause(float height)
    {
        const float x = 46;
        float y = height * .24f;
        bool paused = mode == Mode.Paused;
        string heading = paused ? "Paused" : rampage.Outcome == RampageRound.Result.Won ? "Stage 4 reached" : "Time's up";
        Text(x, y, 440, 31, PlayerName, 19, Mint, true);
        Text(x, y + 35, 520, 70, heading, 48, Pale, true);
        string summary = rampage.FreeSwim ? $"Free Swim  ·  Stage {rampage.Stage}"
            : $"{rampage.Score} pts  •  Stage {rampage.HighestStage}/4  •  {rampage.Deaths} deaths";
        Text(x, y + 114, 500, 32, summary, 18, SoftText);
        if (Action(new Rect(x, y + 172, 208, 44), paused ? "Resume dive" : "Play again", Mint, true))
        {
            if (paused) session.ResumeOrRetry();
            else session.StartRound();
        }
        if (Action(new Rect(x, y + 227, 208, 44), "Choose species", Mint, false))
        {
            highlightedSpecies = playerSpecies;
            session.ShowSpeciesPicker();
        }
        if (paused) Text(x, y + 287, 500, 28, "W / S Swim   Shift Sprint   LMB Bite   RMB Eat", 15, SoftText);
        if (paused && rampage.FreeSwim && Action(new Rect(x, y + 327, 208, 38), "Exit game", Mint, false))
            Application.Quit();
    }

    void DrawRampageHud(float width, float height)
    {
        if (rampage.FreeSwim)
        {
            const float stageWidth = 106;
            float stageX = width - stageWidth - 22;
            Rounded(new Rect(stageX, 20, stageWidth, 33), DeepGlass, 9);
            Text(stageX + 12, 20, stageWidth - 24, 33, $"Stage {level}", 17, Pale, true);
            if (freshStartTime > 0)
                Text(25, height - 68, 220, 23, "Starting over", 15, Pale, true);
            return;
        }

        const float size = 195;
        float x = width - size - 22;
        int seconds = Mathf.CeilToInt(rampage.Remaining);
        Rounded(new Rect(x, 20, size, 43), DeepGlass, 10);
        Text(x + 12, 21, 70, 41, $"{seconds / 60:00}:{seconds % 60:00}", 22, Pale, true);
        Text(x + 86, 21, 104, 41, $"Stage {level}/4  ·  {rampage.Score}", 14, Mint, true);
        if (rampage.Frenzied)
            Text(x + 3, 68, size, 25, $"Frenzy  {Mathf.CeilToInt(rampage.FrenzyRemaining)}s", 15, Amber, true);
        if (rampage.Respawning)
            Text(30, height - 60, 260, 38, $"Respawn in {Mathf.CeilToInt(rampage.RespawnRemaining)}", 19, Pale, true);
    }

    void Meter(float x,float y,float value,Color color){
        Rounded(new Rect(x,y,51,4),new Color(.71f,.85f,.87f,.21f),2);
        if(value>0)Rounded(new Rect(x,y,51*Mathf.Clamp01(value),4),color,2);
    }
    void DrawVitals(float height){
        float x=25,y=height-41;
        Color healthColor=Color.Lerp(new Color(1,.54f,.55f),Color.white,Mathf.Clamp01(ouch*1.5f));
        Rounded(new Rect(x,y,278,24),new Color(.028f,.082f,.098f,.74f),12);
        Rounded(new Rect(x+15,y+11,9,2),healthColor,1);
        Rounded(new Rect(x+18.5f,y+7.5f,2,9),healthColor,1);
        Meter(x+29,y+10,health/PlayerProfile.playerHealth,healthColor);
        Meter(x+90,y+10,stamina/100,Mint);
        Meter(x+151,y+10,gut/FoodSystem.StomachCapacity,Amber);
        float progress=RaisesBrood||level==1?digested/GrowthThreshold:
            level==2?Mathf.InverseLerp(PlayerProfile.NutritionForStage(2),GrowthThreshold,digested):denHoldTime/DenHoldRequired;
        if (rampage != null) progress = rampage.StageProgress;
        else if(RaisesBrood&&nest==Nest.Eggs)progress=1-eggTime/HatchDuration;
        else if(RaisesBrood&&level>=3)progress=broodFed/3f;
        Meter(x+212,y+10,progress,nestUnderThreat?Amber:new Color(.71f,.74f,1f));
        if(rampage==null&&RaisesBrood&&level>=2&&nest>=Nest.Eggs){
            for(int i=0;i<3;i++)
                Rounded(new Rect(x+3+i*11,y-15,7,9),i<broodFed?Mint:new Color(.82f,.95f,.91f,.40f),3.5f);
        }
    }
    void DrawDiveGoals(float width,float height){
        if(!bite.Active&&(nearFood!=null||wholePrey!=null)){
            Vector3 mealPosition=nearFood!=null?nearFood.Model.position:wholePrey.model.position;
            Color mealColor=FoodSystem.CanStore(gut, SelectedMealAmount)?Mint:SoftText;
            DrawObjectiveMarker(mealPosition,width,height,mealColor);
            return;
        }
        if (rampage != null && !RaisesBrood) return;
        if(RaisesBrood){
            if(firstGoal==FirstGoal.FindFood&&nearFood==null){
                Morsel foodPatch=food.FirstPlankton();
                if(foodPatch!=null)DrawObjectiveMarker(foodPatch.Model.position,width,height,Mint);
            }else if(level>=2&&nest==Nest.Empty){
                bool primaryThreat=IsNestThreatened(NestPoint);
                bool reserveThreat=IsNestThreatened(reserveNest);
                bool guideToReserve=primaryThreat&&!reserveThreat;
                DrawObjectiveMarker(NestPoint,width,height,primaryThreat?Amber:Mint,!guideToReserve);
                DrawObjectiveMarker(reserveNest,width,height,reserveThreat?Amber:Mint,guideToReserve);
            }else if(nest==Nest.Eggs||nest==Nest.Fry){
                DrawObjectiveMarker(activeNest,width,height,nestUnderThreat?Amber:Mint,true);
            }else if(firstGoal==FirstGoal.ReturnToShelter){
                DrawObjectiveMarker(NestPoint,width,height,Mint,true);
            }
        }else if(level>=3){
            DrawObjectiveMarker(denPoint,width,height,guardRetreated||denGuard.Dead?Mint:Amber,true);
        }else if(firstGoal==FirstGoal.ContestCatch){
            DrawObjectiveMarker(hideout,width,height,Mint,true);
        }else if(firstCatch!=null&&firstCatch.portions>0&&!bite.Active){
            DrawObjectiveMarker(firstCatch.model.position,width,height,Amber);
        }else if(level==2&&!visitedOuterSchool){
            DrawObjectiveMarker(OuterSchool,width,height,Amber,true);
        }
    }
    void OnGUI(){
        float scale=Mathf.Min(Screen.width/1120f,Screen.height/640f);
        GUI.matrix=Matrix4x4.Scale(new Vector3(scale,scale,1));
        float width=Screen.width/scale,height=Screen.height/scale;
        if(mode==Mode.Title){DrawSpeciesPicker(width,height);return;}
        if(mode!=Mode.Dive){DrawPause(width,height);return;}

        if(Event.current.type!=EventType.Repaint)return;
        if (rampage != null) DrawRampageHud(width, height);
        if (rampage?.Respawning == true) return;
        DrawDiveGoals(width,height);
        DrawBiteFeedback(width,height);
        DrawVitals(height);
    }
}

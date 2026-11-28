using System.Collections.Generic;
using UnityEngine;

public sealed class Dive : MonoBehaviour {
    class Animal {
        public Transform model;
        public MeshRenderer renderer;
        public Animal opponent;
        public int kind,hp,bites;
        public float timer,fear,phase,windup,carcassLife;
        public bool aimingAtPlayer,juvenileChromis;
        public Vector3 home,recoil;
        public bool Dead=>hp<=0;
    }
    enum FoodKind {Flesh,Plankton}
    class Morsel {public Transform model;public FoodKind kind;public Animal source;public float life=65;}
    readonly List<Animal> school=new List<Animal>();
    readonly List<Morsel> food=new List<Morsel>();
    readonly List<Transform> brood=new List<Transform>();
    readonly Mesh[] models=new Mesh[4];
    readonly string[] species={"Blue-green chromis","Ocellaris clownfish","Coral sentinel","Peacock grouper"};
    Material skin;Mesh morselMesh,planktonMesh,eggMesh;Transform hero;MeshRenderer heroRenderer;MeshFilter heroMesh;Camera cam; AudioSource sound; AudioClip snap,whiff,swallow;
    ReefAudio audioMix;
    MaterialPropertyBlock jawPose;
    static readonly int JawOpen=Shader.PropertyToID("_JawOpen");
    static readonly int ReefWaterColor=Shader.PropertyToID("_ReefWaterColor");
    static readonly Color ShallowWater=LagoonWorld.Tint("329FCB");
    static readonly Color NurseryWater=LagoonWorld.Tint("429D8A");
    static readonly Color DeepWater=LagoonWorld.Tint("18537D");
    const float BiteWindup=.14f, BiteContactEnd=.25f, BiteFinish=.49f;
    const float BiteRecovery=.32f, BiteCost=10f;
    float biteTime=-1,bitePunch,biteRecovery;
    bool biteResolved;
    Vector3 previousMouth,hitLocation;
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
    float yaw,pitch,pace,stamina,health,gut,digested,cooldown,ouch;
    int level,kills;Animal wholePrey;Morsel nearFood;
    const float StomachCapacity=.61f, MorselMeal=.15f, JuvenileMeal=.24f, WholeMeal=.30f;
    const float FirstGrouperGrowth=.5f, TerritorialGrowth=1.1f, DenHoldRequired=12f, DenRadius=2.4f;
    float GrowthThreshold=>RaisesBrood?.75f:level==1?FirstGrouperGrowth:TerritorialGrowth;
    enum Mode{Title,Dive,Paused,Dead,Won} Mode mode;
    enum PlayerSpecies{Clownfish=1,Grouper=3}
    PlayerSpecies playerSpecies=PlayerSpecies.Clownfish;
    PlayerSpecies highlightedSpecies=PlayerSpecies.Clownfish;
    bool RaisesBrood=>playerSpecies==PlayerSpecies.Clownfish;
    string PlayerName=>species[(int)playerSpecies];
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
        LagoonWorld.Create();
        for(int i=0;i<4;i++)models[i]=ReefMesh.Fish(i);
        var chunk=new ReefMesh();chunk.Limb(Vector3.down*.10f,Vector3.up*.11f,.17f,.07f,LagoonWorld.Tint("A92E44"),LagoonWorld.Tint("FFAC87"));
        morselMesh=chunk.Finish("Morsel");
        var plankton=new ReefMesh();
        Color green=LagoonWorld.Tint("3E9952"),tip=LagoonWorld.Tint("DEFF89");
        for(int blade=0;blade<5;blade++){
            float angle=blade*2.39996f;
            Vector3 root=new Vector3(Mathf.Cos(angle),0,Mathf.Sin(angle));
            plankton.Limb(root*.04f,root*.13f+Vector3.up*(.13f+.026f*blade),.045f,.009f,green,tip,8);
        }
        planktonMesh=plankton.Finish("Plankton patch placeholder");
        var egg=new ReefMesh();
        Color shell=LagoonWorld.Tint("FFD38B"),baseColor=LagoonWorld.Tint("BA6C3C");
        egg.Limb(Vector3.down*.1f,Vector3.down*.045f,.025f,.10f,baseColor,shell,12);
        egg.Limb(Vector3.down*.045f,Vector3.up*.08f,.10f,.084f,shell,shell,12);
        egg.Limb(Vector3.up*.08f,Vector3.up*.14f,.084f,.014f,shell,LagoonWorld.Tint("FFF8CC"),12);
        eggMesh=egg.Finish("Clownfish egg");
        hero=LagoonWorld.Model("Player • Ocellaris clownfish",models[1],skin).transform;
        heroRenderer=hero.GetComponent<MeshRenderer>();
        heroMesh=hero.GetComponent<MeshFilter>();
        cam=Camera.main;if(!cam)cam=new GameObject("Dive camera").AddComponent<Camera>();
        cam.clearFlags=CameraClearFlags.SolidColor;cam.nearClipPlane=.05f;cam.farClipPlane=100;cam.fieldOfView=69;
        cam.allowHDR=true;cam.gameObject.AddComponent<ReefBloom>();
        if(!FindObjectOfType<AudioListener>())cam.gameObject.AddComponent<AudioListener>();
        sound=gameObject.AddComponent<AudioSource>(); snap=BiteSound(true);whiff=BiteSound(false);swallow=Tone("Feed",430,.16f);
        audioMix=gameObject.AddComponent<ReefAudio>();
        ResetDive(); SetMode(Mode.Title);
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
    void SetMode(Mode m){mode=m;bool lockMouse=m==Mode.Dive;Cursor.lockState=lockMouse?CursorLockMode.Locked:CursorLockMode.None;Cursor.visible=!lockMouse;}
    Animal Spawn(int kind,Vector3 p,bool juvenileChromis=false){
        float scale=juvenileChromis?.28f:kind==0?.40f:kind==1?.73f:kind==2?1f:1.65f;
        p=LagoonWorld.FindOpenWater(p,scale);
        var a=new Animal{kind=kind,juvenileChromis=juvenileChromis,home=p,
            hp=juvenileChromis?6:new[]{24,42,65,170}[kind],
            bites=juvenileChromis?1:new[]{3,4,6,9}[kind],phase=Random.value*6};
        a.model=LagoonWorld.Model(juvenileChromis?"Juvenile chromis":species[kind],models[kind],skin).transform;
        a.renderer=a.model.GetComponent<MeshRenderer>();
        a.model.position=p;a.model.localScale=Vector3.one*scale;school.Add(a);return a;
    }
    void Drop(Vector3 position,FoodKind kind,Animal source=null){
        bool plankton=kind==FoodKind.Plankton;
        var piece=LagoonWorld.Model(plankton?"Zooplankton patch":"Edible flesh",plankton?planktonMesh:morselMesh,skin);
        piece.transform.position=position;
        food.Add(new Morsel{model=piece.transform,kind=kind,source=source});
    }
    void ResetDive(){
        Random.InitState(731);
        foreach(var a in school)Destroy(a.model.gameObject);school.Clear();foreach(var f in food)Destroy(f.model.gameObject);food.Clear();
        ClearBrood();
        hero.localScale=Vector3.one*PlayerSize(0);
        hero.position=LagoonWorld.FindOpenWater(RaisesBrood?StartPoint:HuntStart,hero.localScale.x);
        hero.rotation=Quaternion.identity;
        heroMesh.sharedMesh=models[(int)playerSpecies];hero.name="Player • "+PlayerName;cam.fieldOfView=69;
        health=stamina=100;gut=digested=cooldown=yaw=pitch=pace=ouch=0;level=1;kills=0;wholePrey=null;nearFood=null;
        biteTime=-1;bitePunch=biteRecovery=damageTime=0;SetJaw(heroRenderer,0);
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
            if(i==67&&!RaisesBrood)denGuard=fish;
            if(juvenile){
                fish.phase=i*.22f;
                fish.model.rotation=Quaternion.LookRotation(HuntingLane-HuntStart);
            }
            if(i>=9&&i<45)fish.phase=((i-9)/12)*1.7f+Random.Range(-.24f,.24f);
        }
        Drop(LagoonWorld.FindOpenWater(StartPoint+new Vector3(-.25f,0,1.35f),.25f),FoodKind.Plankton);
        for(int i=0;i<5;i++)DropForage();
        if(!RaisesBrood){
            yaw=Vector3.SignedAngle(Vector3.forward,HuntingLane-hero.position,Vector3.up);
            Quaternion facing=Quaternion.Euler(0,yaw,0);
            if(LagoonWorld.CanFit(hero.position,facing*Vector3.forward,hero.localScale.x))hero.rotation=facing;
        }
        cam.transform.position=hero.position-hero.forward*4+Vector3.up;AimCamera(1);
    }
    void Begin(PlayerSpecies selected){playerSpecies=selected;ResetDive();SetMode(Mode.Dive);}
    float PlayerSize(float growth)=>RaisesBrood?Mathf.Lerp(.8f,1.13f,growth):Mathf.Lerp(1.02f,1.58f,growth);
    void AimCamera(float blend){
        Vector3 forward=hero.forward;
        Vector3 desired=hero.position-forward*(2.7f+hero.localScale.x*1.15f+bitePunch*.22f)
            +Vector3.up*(.77f+hero.localScale.x*.40f)+hero.right*(.42f+hero.localScale.x*.50f);
        desired.y=Mathf.Clamp(desired.y,LagoonWorld.Bed(desired.x,desired.z)+.42f,.70f);
        Vector3 anchor=hero.position+Vector3.up*.26f;
        desired=LagoonWorld.ClearCamera(anchor,desired);
        cam.transform.position=LagoonWorld.ClearCamera(anchor,Vector3.Lerp(cam.transform.position,desired,blend));
        Vector3 aim=Mouth(hero)+forward*2.15f+Vector3.up*.21f;
        if((aim-cam.transform.position).sqrMagnitude>.001f)cam.transform.LookAt(aim);
        float sheltered=1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(-3,19,cam.transform.position.z));
        Color shallows=Color.Lerp(ShallowWater,NurseryWater,sheltered);
        Color waterColor=Color.Lerp(shallows,DeepWater,Mathf.InverseLerp(-2,-13,cam.transform.position.y));
        Shader.SetGlobalColor(ReefWaterColor,waterColor);
        cam.backgroundColor=waterColor;
    }
    void Update(){
        audioMix.SetMix(1-cam.transform.position.y,Mathf.Abs(pace),health,mode!=Mode.Dive);
        if(mode==Mode.Title){UpdateSpeciesPreview();return;}
        if(Input.GetKeyDown(KeyCode.Escape)){if(mode==Mode.Dive)SetMode(Mode.Paused);else if(mode==Mode.Paused)SetMode(Mode.Dive);return;}
        if(mode!=Mode.Dive)return;
        float dt=Mathf.Min(Time.deltaTime,.05f);if(dt<=0)return;
        ouch-=dt;cooldown-=dt;damageTime-=dt;
        biteRecovery=Mathf.Max(0,biteRecovery-dt);
        yaw+=Input.GetAxisRaw("Mouse X")*2.15f;pitch=Mathf.Clamp(pitch-Input.GetAxisRaw("Mouse Y")*1.9f,-65,65);
        Quaternion turn=Quaternion.RotateTowards(hero.rotation,Quaternion.Euler(pitch,yaw,0),190*dt);
        if(LagoonWorld.CanFit(hero.position,turn*Vector3.forward,hero.localScale.x))hero.rotation=turn;
        float input=Input.GetKey(KeyCode.W)?1:Input.GetKey(KeyCode.S)?-.5f:0;
        bool sprint=input>0&&Input.GetKey(KeyCode.LeftShift)&&stamina>1;
        float staminaRate=sprint?-20:biteTime>=0||biteRecovery>0?0:12;
        stamina=Mathf.Clamp(stamina+staminaRate*dt,0,100);
        pace=Mathf.MoveTowards(pace,input*(sprint?7:3.7f),dt*8);
        TryStartBite(Input.GetMouseButtonDown(0));
        float lunge=biteTime>=0?Mathf.Clamp01(1-Mathf.Abs(biteTime-.17f)/.10f)*2.4f:0;
        Vector3 p=hero.position+hero.forward*(pace+lunge)*dt;
        hero.position=LagoonWorld.Swim(hero.position,p,hero.forward,hero.localScale.x);
        bitePunch=Mathf.MoveTowards(bitePunch,0,dt*5);
        AimCamera(1-Mathf.Exp(-dt*9));
        AdvanceDigestion(dt,sprint);
        MoveSchool(dt);
        MaintainRivals(dt);
        UpdateBite(dt);
        UpdateFood(dt);
        SelectMeal();
        if(biteTime<0&&Input.GetMouseButton(1)&&cooldown<=0)Eat();
        UpdateFirstGoal();
        if(health<=0)SetMode(Mode.Dead);
        else if(RaisesBrood)UpdateBrood(dt,Input.GetKeyDown(KeyCode.F));
        else UpdateDen(dt);
    }
    void AdvanceDigestion(float dt,bool sprint){
        float rate=RaisesBrood?.09f:.04f;
        float digest=Mathf.Min(gut,dt*rate*(sprint?.5f:1));
        gut-=digest;digested+=digest;health=Mathf.Min(100,health+digest*11);
        float growth=RaisesBrood?Mathf.Clamp01(digested/GrowthThreshold)
            :Mathf.Lerp(.48f,1,Mathf.InverseLerp(FirstGrouperGrowth,TerritorialGrowth,digested));
        if(!RaisesBrood&&digested<FirstGrouperGrowth)growth=.48f*digested/FirstGrouperGrowth;
        float nextSize=PlayerSize(growth);
        if(nextSize>hero.localScale.x&&LagoonWorld.CanFit(hero.position,hero.forward,nextSize))
            hero.localScale=Vector3.one*nextSize;
        if(level<(RaisesBrood?2:3)&&digested>=GrowthThreshold){
            level++;
            audioMix.PlayGrowth();
        }
    }
    void TryStartBite(bool pressed){
        if(!pressed||biteTime>=0||biteRecovery>0||cooldown>0||stamina<BiteCost)return;
        stamina-=BiteCost;
        biteTime=0;
        biteResolved=false;
        previousMouth=Mouth(hero);
    }
    void UpdateSpeciesPreview(){
        if(Input.GetKeyDown(KeyCode.UpArrow)||Input.GetKeyDown(KeyCode.DownArrow))
            highlightedSpecies=highlightedSpecies==PlayerSpecies.Clownfish?PlayerSpecies.Grouper:PlayerSpecies.Clownfish;
        if(Input.GetKeyDown(KeyCode.Return)){Begin(highlightedSpecies);return;}
        hero.position=StartPoint+new Vector3(.26f,0,.05f);
        heroMesh.sharedMesh=models[(int)highlightedSpecies];
        hero.localScale=Vector3.one*(highlightedSpecies==PlayerSpecies.Clownfish?1.03f:1.30f);
        hero.rotation=Quaternion.Euler(-5,112+9*Mathf.Sin(Time.unscaledTime*.51f),-4);
        Vector3 offset=new Vector3(.72f,.58f,-4.18f);
        cam.transform.position=hero.position+offset;
        Vector3 screenRight=Vector3.Cross(Vector3.up,-offset).normalized;
        cam.transform.LookAt(hero.position-screenRight*1.37f);
        cam.fieldOfView=52;cam.backgroundColor=NurseryWater;Shader.SetGlobalColor(ReefWaterColor,NurseryWater);
    }
    void ClearBrood(){
        foreach(var child in brood)Destroy(child.gameObject);
        brood.Clear();
    }
    void DropForage(){
        int index=forageIndex++;
        float angle=index*2.39996f;
        float distance=RaisesBrood?2.15f+(index%4)*.75f:2.2f+((index+1)%6)*.70f;
        Vector3 source=RaisesBrood?(index%2!=0?reserveNest:NestPoint):StartPoint;
        Vector3 spot=source+new Vector3(Mathf.Cos(angle)*distance,RaisesBrood?.15f:-.35f,Mathf.Sin(angle)*distance);
        Drop(LagoonWorld.FindOpenWater(spot,.25f),FoodKind.Plankton);
    }
    void UpdateFood(float dt){
        int forage=0;
        for(int i=food.Count-1;i>=0;i--){
            Morsel piece=food[i];
            piece.life-=dt;
            if(piece.life<=0){Destroy(piece.model.gameObject);food.RemoveAt(i);continue;}
            if(piece.kind==FoodKind.Plankton){forage++;continue;}
            Vector3 pos=piece.model.position;
            pos.y=Mathf.Max(LagoonWorld.Bed(pos.x,pos.z)+.13f,pos.y-dt*.08f);
            piece.model.position=pos;piece.model.Rotate(0,dt*13,0);
        }
        forageTime-=dt;
        if(forageTime<=0&&forage<8){DropForage();forageTime=6;}
    }
    void UpdateFirstGoal(){
        if(firstGoal==FirstGoal.ReturnToShelter&&(NearNursery(NestPoint,.9f)||NearNursery(reserveNest,.9f)))
            firstGoal=FirstGoal.Complete;
        if(firstCatch==null)return;
        if(firstGoal==FirstGoal.ScavengeCatch&&firstCatch.bites<=0&&!food.Exists(piece=>piece.source==firstCatch)){
            firstCatch=null;
            firstGoal=FirstGoal.FindFood;
        }else if(firstGoal==FirstGoal.ContestCatch&&(firstCatch.bites<=0||ReachedHideout())){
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
            if(rival.Dead||!Carnivore(rival.kind)||(rival==denGuard&&guardRetreated))continue;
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
            SetMode(Mode.Won);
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
                    Transform fry=LagoonWorld.Model("Clownfish fry",models[1],skin).transform;
                    fry.localScale=Vector3.one*.17f;
                    fry.position=EggPosition(i);
                    brood.Add(fry);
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
                Transform egg=LagoonWorld.Model("Clownfish egg",eggMesh,skin).transform;
                egg.position=EggPosition(i);
                brood.Add(egg);
            }
            nest=Nest.Eggs;eggTime=HatchDuration;audioMix.PlayNestCue();
        }else if(nest==Nest.Fry){
            if(provisions==0||!NearNursery(activeNest,ShelterRadius))return;
            provisions--;
            brood[broodFed++].localScale=Vector3.one*.29f;
            audioMix.PlayNestCue();
            if(broodFed==brood.Count){nest=Nest.Complete;level=4;SetMode(Mode.Won);}
        }
    }
    void SetJaw(MeshRenderer renderer,float opening){
        jawPose.SetFloat(JawOpen,opening);
        renderer.SetPropertyBlock(jawPose);
    }
    static Vector3 Mouth(Transform fish){
        return fish.TransformPoint(0,-.045f,.91f);
    }
    static bool TryGetBiteContact(Transform attacker,Vector3 previous,Vector3 current,Transform fish,
        float bodyWidth,out float distanceSquared,out Vector3 contact){
        Vector3 axis=fish.forward;
        float scale=fish.localScale.x;
        Vector3 center=fish.position;
        float reach=.28f*attacker.localScale.x+bodyWidth*scale;
        distanceSquared=reach*reach;
        contact=Vector3.zero;
        bool found=false;
        for(int sample=0;sample<3;sample++){
            Vector3 mouth=Vector3.Lerp(previous,current,sample*.5f);
            float along=Mathf.Clamp(Vector3.Dot(mouth-center,axis),-.64f*scale,.58f*scale);
            Vector3 body=center+axis*along;
            float distance=(body-mouth).sqrMagnitude;
            if(!(distance<distanceSquared)||Vector3.Dot(body-attacker.position,attacker.forward)<.51f*attacker.localScale.x
                ||LagoonWorld.BlocksSight(attacker.position,mouth)||LagoonWorld.BlocksSight(mouth,body))continue;
            distanceSquared=distance;
            contact=(mouth+body)*.5f;
            found=true;
        }
        return found;
    }
    static float BodyWidth(int speciesIndex){
        switch(speciesIndex){
            case 1:return .36f;
            case 2:return .41f;
            case 3:return .30f;
            default:return .26f;
        }
    }
    Animal FindBiteContact(Vector3 previous,Vector3 current,out Vector3 contact){
        Animal closest=null;float best=float.PositiveInfinity;contact=Vector3.zero;
        foreach(var animal in school){
            if(animal.Dead&&(RaisesBrood||animal.bites<=0||animal.juvenileChromis))continue;
            if(!TryGetBiteContact(hero,previous,current,animal.model,BodyWidth(animal.kind),out float distance,out Vector3 point)
                ||distance>=best)continue;
            best=distance;closest=animal;contact=point;
        }
        return closest;
    }
    void UpdateBite(float dt){
        if(biteTime<0)return;
        float previousTime=biteTime;
        biteTime+=dt;
        Vector3 mouth=Mouth(hero);
        if(!biteResolved&&biteTime>=BiteWindup&&previousTime<=BiteContactEnd){
            float start=Mathf.Clamp01((BiteWindup-previousTime)/dt);
            float end=Mathf.Clamp01((BiteContactEnd-previousTime)/dt);
            Animal hit=FindBiteContact(Vector3.Lerp(previousMouth,mouth,start),Vector3.Lerp(previousMouth,mouth,end),out Vector3 contact);
            if(hit!=null){
                biteResolved=true;bitePunch=1;
                Bite(hit,contact);
            }
        }
        if(!biteResolved&&biteTime>=BiteContactEnd){
            biteResolved=true;sound.PlayOneShot(whiff,.58f);
        }
        previousMouth=mouth;
        float opening=biteTime<BiteWindup?Mathf.SmoothStep(0,1,biteTime/BiteWindup)
            :1-Mathf.SmoothStep(0,1,(biteTime-BiteWindup)/.095f);
        SetJaw(heroRenderer,opening);
        if(biteTime>=BiteFinish){
            biteTime=-1;
            biteRecovery=BiteRecovery;
        }
    }
    bool CanEat(FoodKind kind)=>RaisesBrood?kind==FoodKind.Plankton:kind==FoodKind.Flesh;
    bool CanSwallow(Animal prey)=>!RaisesBrood&&prey!=null&&prey.kind==0
        &&(prey.juvenileChromis?prey.Dead&&prey.bites>0:level>=3&&!prey.Dead);
    static bool Carnivore(int kind)=>kind>=2;
    void SelectMeal(){
        nearFood=null;wholePrey=null;
        Vector3 mouth=Mouth(hero);
        if(LagoonWorld.BlocksSight(hero.position,mouth))return;
        float bestFood=1.15f;
        foreach(var f in food){if(!CanEat(f.kind))continue;Vector3 d=f.model.position-mouth;float n=d.magnitude;
            if(n<bestFood&&(n<.24f||Vector3.Dot(hero.forward,d.normalized)>.15f)
                &&!LagoonWorld.BlocksSight(mouth,f.model.position)){nearFood=f;bestFood=n;}}
        if(nearFood!=null||RaisesBrood)return;
        float best=float.PositiveInfinity;
        foreach(Animal prey in school){
            if(!CanSwallow(prey)||!TryGetBiteContact(hero,mouth,mouth,prey.model,BodyWidth(prey.kind),out float distance,out _)
                ||distance>=best)continue;
            wholePrey=prey;
            best=distance;
        }
    }
    void Bite(Animal a,Vector3 contact){
        sound.PlayOneShot(snap);
        a.recoil=hero.forward*(a.Dead?.55f:1.15f)/Mathf.Max(a.model.localScale.x,.65f);
        if(a.Dead){
            Drop(contact+Vector3.up*.12f,FoodKind.Flesh,a);a.bites--;a.model.localScale*=.93f;
            if(a.bites==0)Remove(a);
            return;
        }
        int strength=RaisesBrood?(level==1?8:13):17+6*(Mathf.Min(level,3)-1);
        biteDamage=Mathf.Min(a.hp,strength);
        Strike(a,biteDamage);
        hitLocation=contact;
        damageTime=DamageDuration;
        Blood(contact);
        if(a.Dead){
            kills++;
            if(!RaisesBrood&&!a.juvenileChromis&&firstGoal==FirstGoal.FindFood){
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
    void Blood(Vector3 p){
        var g=new GameObject("Blood plume");g.transform.position=p;
        var fx=g.AddComponent<ParticleSystem>();fx.Stop(true,ParticleSystemStopBehavior.StopEmittingAndClear);
        var main=fx.main;main.loop=false;main.startLifetime=.66f;main.startSize=.12f;main.startSpeed=.48f;main.startColor=new Color(.57f,.055f,.12f,.68f);
        var renderer=fx.GetComponent<ParticleSystemRenderer>();renderer.sharedMaterial=bloodMaterial;
        var em=fx.emission;em.rateOverTime=0;fx.Play();fx.Emit(15);Destroy(g,1);
    }
    Material bloodMat;Material bloodMaterial{get{if(!bloodMat)bloodMat=new Material(Resources.Load<Shader>("Plume"));return bloodMat;}}
    void Remove(Animal a){
        school.Remove(a);
        Destroy(a.model.gameObject);
        if(wholePrey==a)wholePrey=null;
    }
    float SelectedMealAmount=>nearFood!=null?MorselMeal:wholePrey!=null
        ?(wholePrey.juvenileChromis?JuvenileMeal:WholeMeal):0;
    void Eat(){
        float amount=SelectedMealAmount;
        if(amount<=0||gut+amount>StomachCapacity)return;
        Morsel meal=nearFood;
        if(meal!=null){
            Destroy(meal.model.gameObject);
            food.Remove(meal);
            nearFood=null;
        }else{
            if(!wholePrey.Dead)kills++;
            Remove(wholePrey);
        }
        gut+=amount;cooldown=.35f;sound.PlayOneShot(swallow);
        if(firstGoal==FirstGoal.FindFood&&RaisesBrood){
            firstGoal=FirstGoal.ReturnToShelter;
        }else if(firstGoal==FirstGoal.ScavengeCatch&&meal!=null&&meal.source==firstCatch){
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
            bool rival=Carnivore(other.kind);
            if(!rival&&(hunter.kind!=3||other.kind!=0))continue;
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
        foreach(Animal animal in school)if(animal.kind==3&&!animal.Dead)hunters++;
        if(hunters<2)Spawn(3,new Vector3(hunters==0?-8:4,-4.8f,24));
    }
    void MoveSchool(float dt){
        bool protectedAtNursery=RaisesBrood&&InShelter;
        foreach(Animal animal in school){
            Transform fish=animal.model;
            Vector3 position=fish.position;
            Vector3 recoil=animal.recoil*dt;
            animal.recoil*=Mathf.Exp(-8*dt);
            if(animal.Dead){
                animal.carcassLife-=dt;
                if(animal.carcassLife<=0){animal.bites=0;continue;}
                Vector3 sink=position+recoil+Vector3.down*(.25f*dt);
                fish.position=LagoonWorld.Swim(position,sink,fish.forward,fish.localScale.x);
                Quaternion rest=Quaternion.Slerp(fish.rotation,Quaternion.Euler(0,fish.eulerAngles.y,83),dt*3);
                if(LagoonWorld.CanFit(fish.position,rest*Vector3.forward,fish.localScale.x))fish.rotation=rest;
                continue;
            }
            animal.timer-=dt;animal.fear-=dt;
            Vector3 toPlayer=hero.position-position;
            float playerDistance=toPlayer.magnitude;
            bool isGuard=animal==denGuard;
            bool retreating=isGuard&&guardRetreated;
            bool defending=isGuard&&(hero.position-denPoint).sqrMagnitude<42
                &&(position-denPoint).sqrMagnitude<64;
            bool chasingCatch=animal==scavenger&&!RaisesBrood&&firstCatch!=null&&firstCatch.bites>0
                &&(firstGoal==FirstGoal.ScavengeCatch||firstGoal==FirstGoal.ContestCatch)
                &&(firstCatch.model.position-position).sqrMagnitude<225;
            bool nurseryHunter=RaisesBrood&&animal==scavenger;
            bool nestRaid=nurseryHunter&&(nest==Nest.Eggs||nest==Nest.Fry)&&!NearNursery(activeNest,ShelterRadius)
                &&(position-activeNest).sqrMagnitude<144;
            float playerRange=animal.kind==3?8:animal.kind==2&&(animal.fear>0||!RaisesBrood)?5.5f:0;
            if(nurseryHunter&&firstGoal==FirstGoal.FindFood)playerRange=0;
            if(chasingCatch||nestRaid)playerRange=3.6f;
            bool attacksPlayer=!protectedAtNursery&&!retreating&&(!isGuard||defending)
                &&playerDistance<playerRange&&!LagoonWorld.BlocksSight(position,hero.position);
            Animal opponent=Carnivore(animal.kind)&&!isGuard&&!chasingCatch&&!nurseryHunter
                ?FindOpponent(animal,position,attacksPlayer?playerDistance:float.PositiveInfinity):null;
            Animal carcass=null;
            if(animal.kind==3&&!isGuard&&!attacksPlayer&&!nurseryHunter){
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
            bool scattering=RaisesBrood&&animal.kind==0&&scavenger!=null&&!scavenger.Dead
                &&(position-scavenger.model.position).sqrMagnitude<9;
            Vector3 direction=retreating?denPoint+new Vector3(-10,1,6)-position
                :carcass!=null?carcass.model.position-position:opponent!=null?opponent.model.position-position:attacksPlayer?toPlayer:
                nestRaid?activeNest-position:scattering?position-scavenger.model.position:
                animal.kind<2&&(animal.fear>0||playerDistance<2.1f)?-toPlayer:roam-position;
            if(direction.sqrMagnitude>.001f){
                Quaternion nextTurn=Quaternion.RotateTowards(fish.rotation,Quaternion.LookRotation(direction),dt*100);
                if(LagoonWorld.CanFit(position,nextTurn*Vector3.forward,fish.localScale.x))fish.rotation=nextTurn;
            }
            float speed=retreating?(direction.sqrMagnitude>1?3.6f:0)
                :attacking?3.2f:carcass!=null?2.45f:nestRaid?(direction.sqrMagnitude>3?1.9f:0)
                :animal.fear>0||scattering?2.7f:.82f;
            Vector3 moved=LagoonWorld.Swim(position,position+recoil+fish.forward*(speed*dt),fish.forward,fish.localScale.x);
            if((moved-position).sqrMagnitude<.09f*speed*speed*dt*dt){
                Vector3 flank=(fish.right*(Mathf.Sin(animal.phase)>0?1:-1)+Vector3.up*.55f).normalized;
                moved=LagoonWorld.Swim(position,position+flank*(speed*.8f*dt),fish.forward,fish.localScale.x);
            }
            fish.position=moved;
            if(retreating)continue;
            if(carcass!=null&&animal.windup<=0&&animal.timer<=0){
                Vector3 mouth=Mouth(fish);
                if(TryGetBiteContact(fish,mouth,mouth,carcass.model,BodyWidth(carcass.kind),out _,out _)){
                    carcass.bites--;carcass.model.localScale*=.93f;animal.timer=1.25f;
                }
            }
            AdvancePredatorBite(animal,attacksPlayer,opponent,protectedAtNursery,dt);
        }
        for(int i=school.Count-1;i>=0;i--)
            if(school[i].Dead&&school[i].bites<=0)Remove(school[i]);
    }
    Animal FindCarcass(Vector3 position){
        Animal nearest=null;float best=11*11;
        foreach(Animal candidate in school){
            if(!candidate.Dead||candidate.bites<=0)continue;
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
                Vector3 mouth=Mouth(fish);
                if(!protectedAtNursery&&TryGetBiteContact(fish,mouth,mouth,hero,BodyWidth((int)playerSpecies),out _,out _)){
                    health-=hunter.kind==3?29:13;ouch=.55f;sound.PlayOneShot(snap,.49f);
                }
            }else if(hunter.opponent!=null&&!hunter.opponent.Dead&&hunter.opponent.model){
                Animal victim=hunter.opponent;
                Vector3 mouth=Mouth(fish);
                if(TryGetBiteContact(fish,mouth,mouth,victim.model,BodyWidth(victim.kind),out _,out Vector3 contact)){
                    victim.recoil=fish.forward*.82f/Mathf.Max(victim.model.localScale.x,.65f);
                    Strike(victim,hunter.kind==3?23:12);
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
        if(biteTime<0&&damageTime<=0)return;

        if(biteTime>=0){
            Vector3 position=Mouth(hero)+hero.forward*(.12f*hero.localScale.x);
            Vector3 point=cam.WorldToViewportPoint(position);
            if(point.z>0){
                var centre=new Vector2(point.x*width,(1-point.y)*height);
                float open=biteTime<BiteWindup?Mathf.SmoothStep(0,1,biteTime/BiteWindup)
                    :1-Mathf.SmoothStep(0,1,(biteTime-BiteWindup)/.12f);
                float fade=1-Mathf.SmoothStep(0,1,(biteTime-.27f)/.18f);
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
        Text(rect.x+30,rect.y+11,rect.width-45,30,species[(int)choice],23,Pale,true);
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
        SpeciesCard(new Rect(x,top+123,cardWidth,79),PlayerSpecies.Clownfish,"Forage for plankton and raise a brood",Mint);
        SpeciesCard(new Rect(x,top+215,cardWidth,79),PlayerSpecies.Grouper,"Hunt fish and challenge other predators",Amber);
        if(Action(new Rect(x,top+322,cardWidth,49),"Dive as "+species[(int)highlightedSpecies]+"   ›",speciesColor,true))
            Begin(highlightedSpecies);
        Text(x,top+389,cardWidth,29,"↑  ↓   Select     •     Enter   Dive",14,SoftText);

        Rect detail=new Rect(width-358,height-114,321,79);
        Rounded(detail,new Color(.024f,.065f,.077f,.82f));
        Text(detail.x+16,detail.y+8,detail.width-32,34,species[(int)highlightedSpecies],25,Pale,true);
        Text(detail.x+16,detail.y+42,detail.width-32,25,gold?"Nursery forager":"Territorial reef predator",15,speciesColor);
    }
    void DrawPause(float width,float height){
        Backdrop(width,height);
        float x=46,y=height*.24f;
        Color speciesColor=RaisesBrood?Mint:Amber;
        string heading=mode==Mode.Dead?"Dive ended":mode==Mode.Won?(RaisesBrood?"Brood raised":"Den claimed"):"Paused";
        Text(x,y,440,31,PlayerName,19,speciesColor,true);
        Text(x,y+37,520,74,heading,54,Pale,true);
        string summary=mode==Mode.Won?(RaisesBrood?"All three fry have been fed.":"You drove out or defeated the guard and held the den.")
            :"Stage "+level+"  •  Catches "+kills;
        Text(x,y+118,490,42,summary,18,SoftText);
        if(Action(new Rect(x,y+194,214,47),mode==Mode.Dead?"Try again":"Resume dive",speciesColor,true)){
            if(mode==Mode.Dead)ResetDive();
            SetMode(Mode.Dive);
        }
        if(Action(new Rect(x,y+254,214,45),"Choose species",speciesColor,false)){
            highlightedSpecies=playerSpecies;SetMode(Mode.Title);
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
        Meter(x+29,y+10,health/100,healthColor);
        Meter(x+90,y+10,stamina/100,Mint);
        Meter(x+151,y+10,gut/StomachCapacity,Amber);
        float progress=RaisesBrood||level==1?digested/GrowthThreshold:
            level==2?Mathf.InverseLerp(FirstGrouperGrowth,TerritorialGrowth,digested):denHoldTime/DenHoldRequired;
        if(RaisesBrood&&nest==Nest.Eggs)progress=1-eggTime/HatchDuration;
        else if(RaisesBrood&&level>=3)progress=broodFed/3f;
        Meter(x+212,y+10,progress,nestUnderThreat?Amber:new Color(.71f,.74f,1f));
        if(RaisesBrood&&level>=2&&nest>=Nest.Eggs){
            for(int i=0;i<3;i++)
                Rounded(new Rect(x+3+i*11,y-15,7,9),i<broodFed?Mint:new Color(.82f,.95f,.91f,.40f),3.5f);
        }
    }
    void DrawDiveGoals(float width,float height){
        if(biteTime<0&&(nearFood!=null||wholePrey!=null)){
            Vector3 mealPosition=nearFood!=null?nearFood.model.position:wholePrey.model.position;
            Color mealColor=gut+SelectedMealAmount<=StomachCapacity?Mint:SoftText;
            DrawObjectiveMarker(mealPosition,width,height,mealColor);
            return;
        }
        if(RaisesBrood){
            if(firstGoal==FirstGoal.FindFood&&nearFood==null){
                Morsel foodPatch=food.Find(piece=>piece.kind==FoodKind.Plankton);
                if(foodPatch!=null)DrawObjectiveMarker(foodPatch.model.position,width,height,Mint);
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
        }else if(firstCatch!=null&&firstCatch.bites>0&&biteTime<0){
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
        DrawDiveGoals(width,height);
        DrawBiteFeedback(width,height);
        DrawVitals(height);
    }
}

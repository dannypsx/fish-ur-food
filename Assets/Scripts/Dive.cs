using System.Collections.Generic;
using UnityEngine;

public sealed class Dive : MonoBehaviour {
    class Animal {public Transform model;public int kind,hp,bites;public float timer,fear,phase;public Vector3 home;public bool Dead{get{return hp<=0;}}}
    class Morsel {public Transform model;public float life=65;}
    readonly List<Animal> school=new List<Animal>();
    readonly List<Morsel> meat=new List<Morsel>();
    readonly Mesh[] models=new Mesh[4];
    readonly string[] species={"Glassback","Goldfin","Coral sentinel","Reef hunter"};
    Material skin;Mesh morselMesh;Transform hero;Camera cam; AudioSource sound; AudioClip snap,swallow;
    float yaw,pitch,pace,stamina,health,gut,digested,cooldown,feedback,ouch;
    int level,kills;bool unlocked;string message="",targetName="";Animal target;Morsel nearFood;
    enum Mode{Title,Dive,Paused,Dead,Won} Mode mode;
    static Vector3 StartPoint{get{return new Vector3(0,-3.8f,-12);}}
    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    static void Launch(){if(!FindObjectOfType<Dive>())new GameObject("Abyssborne").AddComponent<Dive>();}
    void Start(){
        Random.InitState(731);Application.targetFrameRate=60;
        RenderSettings.fog=true;RenderSettings.fogMode=FogMode.ExponentialSquared;
        RenderSettings.fogColor=LagoonWorld.Tint("31868F");RenderSettings.fogDensity=.046f;
        skin=new Material(Resources.Load<Shader>("Lagoon"));
        LagoonWorld.Create(skin);
        for(int i=0;i<4;i++)models[i]=ReefMesh.Fish(i);
        var chunk=new ReefMesh();chunk.Limb(Vector3.down*.10f,Vector3.up*.11f,.17f,.07f,LagoonWorld.Tint("A92E44"),LagoonWorld.Tint("FFAC87"));
        morselMesh=chunk.Finish("Morsel");
        hero=LagoonWorld.Model("Player • Goldfin",models[1],skin).transform;
        cam=Camera.main;if(!cam)cam=new GameObject("Dive camera").AddComponent<Camera>();
        cam.clearFlags=CameraClearFlags.SolidColor;cam.backgroundColor=RenderSettings.fogColor;cam.nearClipPlane=.05f;cam.farClipPlane=100;cam.fieldOfView=66;
        if(!FindObjectOfType<AudioListener>())cam.gameObject.AddComponent<AudioListener>();
        sound=gameObject.AddComponent<AudioSource>(); snap=Tone("Bite",220,.11f);swallow=Tone("Feed",430,.16f);
        ResetDive(); SetMode(Mode.Title);
    }
    AudioClip Tone(string label,float hz,float duration){
        int len=(int)(22050*duration);var samples=new float[len];
        float phase=0;for(int i=0;i<len;i++){float t=(float)i/len;phase+=2*Mathf.PI*hz*(1-.55f*t)/22050;samples[i]=Mathf.Sin(phase)*Mathf.Sin(Mathf.PI*t)*Mathf.Exp(-5*t)*.32f;}
        var clip=AudioClip.Create(label,len,1,22050,false);clip.SetData(samples,0);return clip;
    }
    void SetMode(Mode m){mode=m;bool lockMouse=m==Mode.Dive;Cursor.lockState=lockMouse?CursorLockMode.Locked:CursorLockMode.None;Cursor.visible=!lockMouse;}
    Animal Spawn(int kind,Vector3 p){
        var a=new Animal{kind=kind,home=p,hp=new[]{24,42,65,170}[kind],bites=new[]{3,4,6,9}[kind],phase=Random.value*6};
        a.model=LagoonWorld.Model(species[kind],models[kind],skin).transform;
        a.model.position=p;a.model.localScale=Vector3.one*new[]{.40f,.73f,1f,1.65f}[kind];school.Add(a);return a;
    }
    void Drop(Vector3 p){var c=LagoonWorld.Model("Edible flesh",morselMesh,skin);c.transform.position=p;meat.Add(new Morsel{model=c.transform});}
    void ResetDive(){
        foreach(var a in school)Destroy(a.model.gameObject);school.Clear();foreach(var f in meat)Destroy(f.model.gameObject);meat.Clear();
        hero.position=StartPoint;hero.rotation=Quaternion.identity;hero.localScale=Vector3.one*.8f;
        health=stamina=100;gut=digested=cooldown=yaw=pitch=pace=ouch=0;level=1;kills=0;unlocked=false;target=null;nearFood=null;
        for(int i=0;i<44;i++){int k=i<31?0:i<36?1:i<42?2:3;
            float x=Random.Range(-29f,29),z=k==3?Random.Range(10f,33):Random.Range(-28f,29);
            if(i<9){x=Random.Range(-2.5f,2.5f);z=Random.Range(-10,-4);}
            Spawn(k,new Vector3(x,Mathf.Max(LagoonWorld.Bed(x,z)+1.2f,-4.5f+Random.Range(-.6f,.6f)),z));}
        Drop(StartPoint+new Vector3(0,0,1.1f));cam.transform.position=hero.position-Vector3.forward*4+Vector3.up;AimCamera(1);
        Tell("First meal: swim close to the pink morsel and hold right mouse.");
    }
    void Tell(string s){message=s;feedback=4;}
    void AimCamera(float blend){
        Vector3 forward=hero.forward;Vector3 desired=hero.position-forward*(3.8f+hero.localScale.x)+Vector3.up*.95f;
        desired.y=Mathf.Clamp(desired.y,LagoonWorld.Bed(desired.x,desired.z)+.42f,.70f);
        cam.transform.position=Vector3.Lerp(cam.transform.position,desired,blend);
        cam.transform.LookAt(hero.position+forward*3+Vector3.up*.25f);
    }
    void Update(){
        if(Input.GetKeyDown(KeyCode.Escape)){if(mode==Mode.Dive)SetMode(Mode.Paused);else if(mode==Mode.Paused)SetMode(Mode.Dive);return;}
        if(mode!=Mode.Dive)return;
        float dt=Mathf.Min(Time.deltaTime,.05f);feedback-=dt;ouch-=dt;cooldown-=dt;
        yaw+=Input.GetAxisRaw("Mouse X")*2.15f;pitch=Mathf.Clamp(pitch-Input.GetAxisRaw("Mouse Y")*1.9f,-65,65);
        hero.rotation=Quaternion.RotateTowards(hero.rotation,Quaternion.Euler(pitch,yaw,0),190*dt);
        float input=Input.GetKey(KeyCode.W)?1:Input.GetKey(KeyCode.S)?-.5f:0;
        bool sprint=input>0&&Input.GetKey(KeyCode.LeftShift)&&stamina>1;
        stamina=Mathf.Clamp(stamina+(sprint?-20:12)*dt,0,100);
        pace=Mathf.MoveTowards(pace,input*(sprint?7:3.7f),dt*8);
        Vector3 p=hero.position+hero.forward*pace*dt;
        p.x=Mathf.Clamp(p.x,-39,39);p.z=Mathf.Clamp(p.z,-39,39);p.y=Mathf.Clamp(p.y,LagoonWorld.Bed(p.x,p.z)+.56f,-.55f);hero.position=p;
        AimCamera(1-Mathf.Exp(-dt*9));
        float digest=Mathf.Min(gut,dt*(sprint?.045f:.09f));gut-=digest;digested+=digest;health=Mathf.Min(100,health+digest*11);
        if(level==1&&digested>=.9f){level=2;hero.localScale=Vector3.one*1.13f;unlocked=true;Tell("Adult Goldfin. Small glassbacks now fit your mouth. Return to the nursery.");}
        SelectTarget();
        if(Input.GetMouseButton(0)&&cooldown<=0)Bite();
        if(Input.GetMouseButton(1)&&cooldown<=0)Eat();
        MoveSchool(dt);
        for(int i=meat.Count-1;i>=0;i--){var f=meat[i];f.life-=dt;var q=f.model.position;q.y=Mathf.Max(LagoonWorld.Bed(q.x,q.z)+.13f,q.y-dt*.08f);f.model.position=q;f.model.Rotate(0,dt*13,0);
            if(f.life<0){Destroy(f.model.gameObject);meat.RemoveAt(i);}}
        if(health<=0)SetMode(Mode.Dead);
        else if(unlocked&&Vector3.Distance(hero.position,StartPoint)<3){unlocked=false;SetMode(Mode.Won);}
    }
    void SelectTarget(){
        nearFood=null;target=null;targetName="";float best=100,bestFood=100;Vector3 mouth=hero.position+hero.forward*.64f*hero.localScale.x;
        foreach(var a in school){Vector3 d=a.model.position-mouth;float dist=d.magnitude;
            if(dist<1.3f+a.model.localScale.x*.5f&&Vector3.Dot(hero.forward,d.normalized)>-.12f&&dist<best){best=dist;target=a;}}
        foreach(var f in meat){Vector3 d=f.model.position-mouth;float n=d.magnitude;if(n<1.5f&&n<bestFood&&Vector3.Dot(hero.forward,d.normalized)>-.25f){nearFood=f;bestFood=n;}}
        if(nearFood!=null)targetName="MORSEL   /   RMB swallow";
        else if(target!=null)targetName=target.Dead?"CARCASS   /   LMB tear   /   "+target.bites+" portions":species[target.kind]+"   /   "+target.hp+" HP";
    }
    void Bite(){
        cooldown=.40f;if(target==null){sound.PlayOneShot(snap,.22f);return;}
        sound.PlayOneShot(snap);var a=target;
        if(a.Dead){Drop(a.model.position+Vector3.up*.22f);a.bites--;a.model.localScale*=.93f;
            if(a.bites==0)Remove(a);Tell("Meat separated. Right mouse to swallow.");return;}
        a.hp-=level==1?14:24;a.fear=5;
        Blood(a.model.position);if(a.Dead){kills++;Tell("Catch secured. Bite the carcass to tear a morsel.");}
    }
    void Blood(Vector3 p){
        var g=new GameObject("Blood plume");g.transform.position=p;
        var fx=g.AddComponent<ParticleSystem>();fx.Stop(true,ParticleSystemStopBehavior.StopEmittingAndClear);
        var main=fx.main;main.loop=false;main.startLifetime=.66f;main.startSize=.12f;main.startSpeed=.48f;main.startColor=new Color(.57f,.055f,.12f,.68f);
        var renderer=fx.GetComponent<ParticleSystemRenderer>();renderer.sharedMaterial=bloodMaterial;
        var em=fx.emission;em.rateOverTime=0;fx.Play();fx.Emit(15);Destroy(g,1);
    }
    Material bloodMat;Material bloodMaterial{get{if(!bloodMat)bloodMat=new Material(Resources.Load<Shader>("Plume"));return bloodMat;}}
    void Remove(Animal a){school.Remove(a);Destroy(a.model.gameObject);target=null;}
    void Eat(){
        if(nearFood==null&&(target==null||target.Dead||target.kind!=0||level<2))return;
        float amount=nearFood!=null?.15f:.30f;
        if(gut+amount>.61f){Tell("Stomach full. Give the meal time to digest.");return;}
        if(nearFood!=null){Destroy(nearFood.model.gameObject);meat.Remove(nearFood);nearFood=null;}else{Remove(target);kills++;}
        gut+=amount;cooldown=.35f;sound.PlayOneShot(swallow);Tell("Swallowed. Digestion fuels growth.");
    }
    void MoveSchool(float dt){
        foreach(var a in school){var t=a.model;var p=t.position;
            if(a.Dead){p.y=Mathf.Max(LagoonWorld.Bed(p.x,p.z)+.22f,p.y-.25f*dt);t.position=p;t.rotation=Quaternion.Slerp(t.rotation,Quaternion.Euler(0,t.eulerAngles.y,83),dt*3);continue;}
            a.timer-=dt;a.fear-=dt;Vector3 to=hero.position-p;float dist=to.magnitude;
            bool attacks=(a.kind==3&&dist<11)||(a.kind==2&&a.fear>0&&dist<6);
            float time=Time.time*.37f+a.phase;
            Vector3 dest=a.home+new Vector3(Mathf.Sin(time)*2,Mathf.Sin(time*.7f)*.42f,Mathf.Cos(time)*2);
            Vector3 direction=attacks?to:(a.kind<2&&(a.fear>0||dist<2.1f)?-to:dest-p);
            if(direction.sqrMagnitude>.001f)t.rotation=Quaternion.RotateTowards(t.rotation,Quaternion.LookRotation(direction),dt*100);
            p+=t.forward*(attacks?3.4f:a.fear>0?2.7f:.82f)*dt;
            p.x=Mathf.Clamp(p.x,-39,39);p.z=Mathf.Clamp(p.z,-39,39);p.y=Mathf.Clamp(p.y,LagoonWorld.Bed(p.x,p.z)+.48f,-.7f);t.position=p;
            if(attacks&&dist<1.65f&&a.timer<=0&&Vector3.Dot(t.forward,to.normalized)>.4f){a.timer=1.4f;health-=a.kind==3?33:14;ouch=.55f;Tell(species[a.kind]+" struck. Turn and sprint out of range.");}
        }
    }
    GUIStyle Font(float px,Color c,bool bold=false){var s=new GUIStyle(GUI.skin.label);s.fontSize=(int)px;s.fontStyle=bold?FontStyle.Bold:FontStyle.Normal;s.normal.textColor=c;return s;}
    void Text(float x,float y,float w,float h,string val,int size,Color c,bool bold=false){GUI.Label(new Rect(x,y,w,h),val,Font(size,c,bold));}
    void Fill(Rect r,Color c){GUI.color=c;GUI.DrawTexture(r,Texture2D.whiteTexture);GUI.color=Color.white;}
    void Bar(float x,float y,string label,float n,Color color){Text(x,y,110,23,label,15,Color.white);Fill(new Rect(x+95,y+7,133,7),new Color(.13f,.22f,.26f));Fill(new Rect(x+95,y+7,133*Mathf.Clamp01(n),7),color);}
    void OnGUI(){
        float k=Mathf.Min(Screen.width/1120f,Screen.height/640f);GUI.matrix=Matrix4x4.Scale(new Vector3(k,k,1));float w=Screen.width/k,h=Screen.height/k;
        Color mint=LagoonWorld.Tint("8DE5C9"),dark=new Color(.025f,.09f,.12f,.88f);
        if(mode!=Mode.Dive){
            Fill(new Rect(0,0,w*.49f,h),dark);float x=45,y=h*.24f;
            Text(x,y,450,30,"NURSERY REEF   /   OFFLINE DEMO 1.0",17,mint,true);
            Text(x,y+35,500,80,mode==Mode.Title?"ABYSSBORNE":mode==Mode.Dead?"Dive ended":mode==Mode.Won?"Reef survived":"Paused",49,Color.white,true);
            Text(x,y+125,w*.43f,95,mode==Mode.Title?"Hunt glassbacks. Tear your catch into morsels. Grow into an adult and return to the nursery.":mode==Mode.Won?"Your Goldfin reached adulthood. Keep exploring or begin a new dive.":"Goldfin  /  Stage "+level+"  /  Catches "+kills,19,Color.white);
            Text(x,y+214,w*.44f,65,"W / S  swim     Mouse  steer     Shift  sprint\nLMB  bite or tear     RMB  swallow     Esc  pause",16,mint);
            if(GUI.Button(new Rect(x,y+295,190,44),mode==Mode.Title?"Begin dive":mode==Mode.Dead?"Try again":"Resume dive")){if(mode==Mode.Dead)ResetDive();SetMode(Mode.Dive);}
            if(mode!=Mode.Title&&GUI.Button(new Rect(x+200,y+295,145,44),"New dive")){ResetDive();SetMode(Mode.Dive);}
            return;
        }
        Fill(new Rect(18,18,265,155),dark);Text(32,26,245,26,"GOLDFIN   /   STAGE "+level,18,mint,true);
        Bar(32,60,"Health",health/100,LagoonWorld.Tint("F19887"));Bar(32,83,"Stamina",stamina/100,mint);
        Bar(32,106,"Stomach",gut/.6f,LagoonWorld.Tint("EDBE7D"));Bar(32,129,"Growth",digested/.9f,LagoonWorld.Tint("9CA7E8"));
        Text(w-330,25,320,50,"NURSERY REEF   /   "+Mathf.RoundToInt(-hero.position.y)+" m",18,Color.white,true);
        if(level==2){float dist=Vector3.Distance(StartPoint,hero.position);Vector3 v=cam.WorldToViewportPoint(StartPoint);
            Text(w-330,52,320,30,"Nursery  "+dist.ToString("0")+" m",15,mint);if(v.z>0)Text(Mathf.Clamp(v.x*w,10,w-80),Mathf.Clamp((1-v.y)*h,74,h-100),105,30,"◇  Home",16,mint);}
        Text(w*.5f-5,h*.5f-12,24,24,"·",22,Color.white);Text(w*.5f-110,h*.58f,420,35,targetName,16,mint,true);
        if(feedback>0){Fill(new Rect(20,h-68,Mathf.Min(810,w-40),43),dark);Text(33,h-58,w-72,33,message,18,Color.white);}
        if(ouch>0)Fill(new Rect(0,0,w,8),new Color(.85f,.12f,.18f,ouch));
    }
}


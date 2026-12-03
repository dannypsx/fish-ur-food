using UnityEngine;

public sealed class LagoonWorld {
    public const float Edge=40f;
    static readonly Vector3 ReefSunDirection = new Vector3(-.39f,.82f,.42f).normalized;
    const int ReefLayer=8, ReefMask=1<<ReefLayer;
    const float ContactSkin=.025f;
    // A rock swim-through beside the clownfish shelter (Dive.NestPoint at -0.75,-4.45,-10.4).
    // Fish collide as capsules of radius 0.35 x scale. The mouths are 0.64 wide, so a stage-1
    // clownfish (scale 0.8, radius 0.28) slips through and every coral hind (scale 1.02 or more,
    // radius 0.357 or more) has to swim around the rock. The open end faces the hind that patrols
    // around (3.2,-5.5) in the clownfish Nursery.
    public static readonly Vector3 SwimThroughShelterEnd=new Vector3(.32f,-4.45f,-9.08f);
    public static readonly Vector3 SwimThroughOpenEnd=new Vector3(1.64f,-4.45f,-7.44f);
    public const float SwimThroughMouthWidth=.64f;
    public const string SwimThroughName="Shelter swim-through";
    public static float Bed(float x,float z){return -7+1.4f*Mathf.Sin(.135f*x)+1.2f*Mathf.Cos(.17f*z)-Mathf.SmoothStep(0,5,Mathf.InverseLerp(4,30,z));}
    public static Color Tint(string hex){Color c;ColorUtility.TryParseHtmlString("#"+hex,out c);return c;}
    public static GameObject Model(string name,Mesh mesh,Material material,Transform parent=null){
        var g=new GameObject(name);g.transform.SetParent(parent,false);g.AddComponent<MeshFilter>().sharedMesh=mesh;g.AddComponent<MeshRenderer>().sharedMaterial=material;return g;
    }

    public static void Create(){
        BuildSun();
        BuildSeabed();
        BuildSeabedRubble();
        PlaceReef();
        Physics.SyncTransforms();
        BuildWater();
        AddMarineSnow();
    }

    static void Capsule(Vector3 centre,Vector3 forward,float scale,out Vector3 tail,out Vector3 head,out float radius){
        Vector3 body=forward*(.43f*scale);
        tail=centre-body;head=centre+body;radius=scale*.35f;
    }

    public static bool CanFit(Vector3 centre,Vector3 forward,float scale){
        Capsule(centre,forward,scale,out Vector3 tail,out Vector3 head,out float radius);
        return !Physics.CheckCapsule(tail,head,radius,ReefMask,QueryTriggerInteraction.Ignore);
    }

    public static Vector3 FindOpenWater(Vector3 position,float scale){
        Vector3 candidate=position;
        for(int i=0;i<9;i++){
            if(CanFit(candidate,Vector3.forward,scale))return candidate;
            candidate.y=Mathf.Min(candidate.y+.46f,-.62f);
        }
        float offset=position.x<0?-.7f:.7f;
        for(int i=0;i<11;i++){
            candidate.x=Mathf.Clamp(offset*i,-39,39);
            if(CanFit(candidate,Vector3.forward,scale))return candidate;
        }
        return new Vector3(0,-3.8f,-12);
    }

    public static Vector3 Swim(Vector3 position,Vector3 next,Vector3 forward,float scale){
        for(int i=0;i<3;i++){
            next.x=Mathf.Clamp(next.x,-39,39);next.z=Mathf.Clamp(next.z,-39,39);
            next.y=Mathf.Clamp(next.y,Bed(next.x,next.z)+.56f,-.55f);
            Vector3 motion=next-position;
            if(motion.sqrMagnitude<=.000001f)break;
            Capsule(position,forward,scale,out Vector3 tail,out Vector3 head,out float radius);
            float distance=motion.magnitude;
            Vector3 direction=motion/distance;
            if(!Physics.CapsuleCast(tail,head,radius,direction,out RaycastHit hit,distance+ContactSkin,ReefMask,QueryTriggerInteraction.Ignore))
                return CanFit(next,forward,scale)?next:position;
            float travelled=Mathf.Clamp(hit.distance-ContactSkin,0,distance);
            Vector3 contact=position+direction*travelled;
            if(travelled>0&&!CanFit(contact,forward,scale))break;
            position=contact;
            next=position+Vector3.ProjectOnPlane(direction*(distance-travelled),hit.normal);
        }
        return position;
    }

    public static Vector3 ClearCamera(Vector3 focus,Vector3 desired){
        Vector3 offset=desired-focus;
        float distance=offset.magnitude;
        if(distance<.01f)return desired;
        Vector3 direction=offset/distance;
        if(Physics.SphereCast(focus,.17f,direction,out RaycastHit hit,distance,ReefMask,QueryTriggerInteraction.Ignore))
            return focus+direction*Mathf.Max(.025f,hit.distance-.065f);
        return desired;
    }

    public static bool BlocksSight(Vector3 start,Vector3 end)
        => Physics.Linecast(start,end,ReefMask,QueryTriggerInteraction.Ignore);

    static void BuildSun(){
        Shader.SetGlobalVector("_ReefSunDirection",ReefSunDirection);
        var sun=new GameObject("Reef sunlight").AddComponent<Light>();
        sun.type=LightType.Directional;
        sun.transform.rotation=Quaternion.LookRotation(-ReefSunDirection);
        sun.shadows=LightShadows.Soft;
        sun.shadowStrength=.91f;
        sun.shadowBias=.08f;
        sun.shadowNormalBias=.25f;
        sun.renderMode=LightRenderMode.ForcePixel;
        QualitySettings.shadows=ShadowQuality.All;
        QualitySettings.shadowDistance=40;
        QualitySettings.shadowResolution=ShadowResolution.High;
        QualitySettings.shadowCascades=4;
    }

    static void BuildSeabed(){
        const int side=121;
        var terrain=new ReefMesh();
        for(int z=0;z<side;z++){
            for(int x=0;x<side;x++){
                float wx=(x-60)*.76f,wz=(z-60)*.76f;
                float relief=(Mathf.PerlinNoise(wx*.58f+20,wz*.58f+20)-.5f)*.16f;
                terrain.Vertex(new Vector3(wx,Bed(wx,wz)+relief,wz),Color.white);
                if(x>0&&z>0){
                    int i=z*side+x;
                    terrain.Quad(i-side-1,i-1,i,i-side);
                }
            }
        }
        var sand=new Material(Resources.Load<Shader>("ReefEnvironment"));
        sand.SetFloat("_Sand",1);
        Model("Rippling sand flats",terrain.Finish("Nursery seabed"),sand);
    }

    static void BuildSeabedRubble()
    {
        var rubble = new ReefMesh();
        var random = new System.Random(842);
        Color basalt = Tint("495660"), limestone = Tint("ADB7A6"), shell = Tint("DBBD9D");
        for (int cluster = 0; cluster < 42; cluster++)
        {
            float centreX = Range(random,-33,33), centreZ = Range(random,-32,37);
            for (int n = 0; n < 8; n++)
            {
                float angle = Range(random,0,Mathf.PI * 2);
                float spread = Range(random,.25f,2.2f);
                float x = centreX + Mathf.Cos(angle) * spread;
                float z = centreZ + Mathf.Sin(angle) * spread;
                float width = Range(random,.032f,.17f);
                Vector3 root = new Vector3(x,Bed(x,z)-.057f,z);
                Vector3 crest = root + new Vector3(width * .36f,width * .90f + .043f,0);
                Color color = n == 0 ? shell : Color.Lerp(basalt,limestone,Range(random,.08f,.88f));
                rubble.Limb(root,crest,width,width * .33f,color * .74f,color,5);
            }
        }
        var material = new Material(Resources.Load<Shader>("ReefEnvironment"));
        var fragments = Model("Sand rubble and shell fragments",rubble.Finish("Seabed rubble"),material);
        fragments.GetComponent<MeshRenderer>().shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
    }

    static float Range(System.Random random,float low,float high){
        return Mathf.Lerp(low,high,(float)random.NextDouble());
    }

    static void PlaceReef(){
        string[] names={"LimestoneShelf","LimestoneBoulder","Staghorn","PlateCoral","TubeSponges","Seagrass","Kelp"};
        var kit=new GameObject[names.Length];
        for(int i=0;i<names.Length;i++)kit[i]=Resources.Load<GameObject>("ReefKit/"+names[i]);

        var reefMaterial=new Material(Resources.Load<Shader>("ReefEnvironment"));
        var grassMaterial=new Material(reefMaterial);
        grassMaterial.SetFloat("_Current",1);
        grassMaterial.SetColor("_Tint",Tint("8FE36C"));
        var kelpMaterial=new Material(grassMaterial);
        kelpMaterial.SetFloat("_Current",1.9f);
        kelpMaterial.SetColor("_Tint",Tint("7EEBAF"));
        var coralMaterials=new Material[5];
        string[] coralColors={"FF638C","68C5DF","FFC477","B18CF0","F48663"};
        for(int i=0;i<coralMaterials.Length;i++){
            coralMaterials[i]=new Material(reefMaterial);
            coralMaterials[i].SetColor("_Tint",Tint(coralColors[i]));
            coralMaterials[i].SetFloat("_Coral",1);
            coralMaterials[i].SetFloat("_Glow",i==1||i==3?.34f:.21f);
        }
        var parent=new GameObject("Nursery reef formations").transform;
        var random=new System.Random(731);

        // Leave the nursery and first hunting route open. Larger formations frame it from either side.
        Vector2[] formations={
            new Vector2(-7,-12),new Vector2(7,-9),new Vector2(-8,-3),new Vector2(8,0),
            new Vector2(-13,8),new Vector2(12,9),new Vector2(-18,17),new Vector2(18,16),
            new Vector2(-9,25),new Vector2(10,26),new Vector2(1,34),new Vector2(-22,-14),
            new Vector2(24,-11),new Vector2(-27,5),new Vector2(27,5),new Vector2(-26,23),
            new Vector2(29,23),new Vector2(-16,-27),new Vector2(16,-26)
        };
        for(int i=0;i<formations.Length;i++){
            Vector2 center=formations[i];
            var formation=new GameObject("Reef formation "+(i+1)).transform;
            formation.SetParent(parent,false);
            float size=i<4?1f:1.6f;
            Place(kit[i%2],reefMaterial,formation,center.x,center.y,size*1.9f,-.24f,random);

            for(int j=0;j<8;j++){
                float angle=(j+Range(random,-.25f,.25f))*Mathf.PI*.25f;
                float distance=Range(random,j<3?1.15f:2.35f,3.85f)*size;
                float x=center.x+Mathf.Cos(angle)*distance;
                float z=center.y+Mathf.Sin(angle)*distance;
                if(j<3){
                    Place(kit[j%2],reefMaterial,formation,x,z,Range(random,.65f,1.25f)*size,-.19f,random);
                }else{
                    int kind=j==7?5:2+(i+j)%3;
                    Place(kit[kind],kind==5?grassMaterial:coralMaterials[(i*3+j)%coralMaterials.Length],formation,x,z,Range(random,.80f,1.55f)*size,-.10f,random);
                }
            }
            for(int j=0;j<8;j++){
                float x=center.x+Range(random,-3,3)*size;
                float z=center.y+Range(random,-3,3)*size;
                int kind=j<5?5:2+(i+j)%3;
                Place(kit[kind],kind==5?grassMaterial:coralMaterials[(i+j*2+1)%coralMaterials.Length],formation,x,z,Range(random,.48f,.91f)*size,-.04f,random);
            }
            if(i%2==0)Place(kit[6],kelpMaterial,formation,center.x+1.3f,center.y+2,Range(random,.80f,1.15f),-.12f,random);
        }

        // Connected limestone ledges form tall silhouettes on the far side of the hunting channel.
        Place(kit[1],reefMaterial,parent,-12,14,3.15f,-.15f,random);
        Place(kit[0],reefMaterial,parent,-11.5f,14.3f,2.4f,1.15f,random);
        Place(kit[0],reefMaterial,parent,-10.6f,14.3f,2.12f,2.8f,random);
        Place(kit[0],reefMaterial,parent,13,19,3.5f,.1f,random);
        Place(kit[1],reefMaterial,parent,13.2f,19.4f,2.6f,1.68f,random);
        Place(kit[0],reefMaterial,parent,12.3f,19.6f,2.2f,3.08f,random);
        Place(kit[3],coralMaterials[0],parent,12.5f,19.1f,1.32f,4.2f,random);
        BuildReefLandmarks(parent,reefMaterial,coralMaterials);
        BuildShelterSwimThrough(parent,reefMaterial,coralMaterials[3]);
        BuildReefGlow(formations);
    }

    // One limestone outcrop with a bore along SwimThroughShelterEnd -> SwimThroughOpenEnd. The bore
    // is narrowest at both mouths and opens up inside, so the chase camera has room behind the fish.
    // Hinds fit inside the wide middle but can never get past a mouth to reach it.
    static void BuildShelterSwimThrough(Transform parent,Material rockMaterial,Material fanMaterial)
    {
        var random=new System.Random(118);
        var rock=new ReefMesh();
        var points=new System.Collections.Generic.List<Vector3>();
        int Add(Vector3 p,Color c){points.Add(p);return rock.Vertex(p,c);}
        void Face(int a,int b,int c,int d,Vector3 outward){
            if(Vector3.Dot(Vector3.Cross(points[b]-points[a],points[c]-points[a]),outward)>=0)rock.Quad(a,b,c,d);
            else rock.Quad(a,d,c,b);
        }

        const int slices=14,sides=28;
        const float hullInset=.5f,wall=.24f;
        Vector3 start=SwimThroughShelterEnd,end=SwimThroughOpenEnd;
        float length=Vector3.Distance(start,end);
        Vector3 along=(end-start)/length,across=Vector3.Cross(Vector3.up,along).normalized;
        Color baseColor=Tint("435057"),warm=Tint("9A8C78"),pale=Tint("A9B5A7"),cavity=Tint("3A464C");
        var ribs=new float[sides];
        for(int j=0;j<sides;j++)ribs[j]=Range(random,.88f,1.14f);
        // Bore cross-section at a fraction of its length: narrow at the mouths, roomy inside.
        Vector2 Bore(float t,float angle){
            float open=Mathf.SmoothStep(0,1,Mathf.Min(t,1-t)/.35f);
            float wobble=1+.05f*open*Mathf.Sin(angle*3+t*12.6f);
            return new Vector2(Mathf.Cos(angle)*Mathf.Lerp(SwimThroughMouthWidth*.5f,.68f,open),
                Mathf.Sin(angle)*Mathf.Lerp(.62f,1f,open))*wobble;
        }
        var inner=new Vector3[slices+1,sides];
        var innerIndex=new int[slices+1,sides];
        var outerIndex=new int[slices+1,sides];
        for(int i=0;i<=slices;i++){
            float s=i/(float)slices;
            Vector3 centre=Vector3.Lerp(start,end,s);
            // The hull is shorter than the bore; the rounded mouths below close the gap.
            float hullAt=Mathf.Lerp(hullInset,length-hullInset,s);
            Vector3 hull=start+along*hullAt;
            float depth=centre.y-(Bed(hull.x,hull.z)-.35f);
            float taper=.6f+.4f*Mathf.Sqrt(Mathf.Max(0,Mathf.Sin(Mathf.PI*s)));
            for(int j=0;j<sides;j++){
                float angle=j*Mathf.PI*2/sides,c=Mathf.Cos(angle),sn=Mathf.Sin(angle);
                Vector2 bore=Bore(s,angle);
                inner[i,j]=centre+across*bore.x+Vector3.up*bore.y;
                float rib=ribs[j]*taper*(.9f+.2f*Mathf.PerlinNoise(i*.45f+3.1f,j*.37f+7.7f));
                var shell=new Vector2(c*1.45f*rib*(1+.45f*Mathf.Max(0,-sn)),sn>=0?sn*1.15f*rib:-Mathf.Pow(-sn,.55f)*depth);
                float least=Bore(hullAt/length,angle).magnitude+wall;
                if(shell.magnitude<least)shell=shell.normalized*least;
                Vector3 outer=hull+across*shell.x+Vector3.up*shell.y;
                float height=Mathf.InverseLerp(-depth,1.2f,shell.y);
                Color stratum=Color.Lerp(baseColor,(i+j/3)%3==1?warm:pale,.25f+.6f*height)*Range(random,.88f,1.08f);
                innerIndex[i,j]=Add(inner[i,j],Color.Lerp(cavity,stratum,.45f));
                outerIndex[i,j]=Add(outer,stratum);
            }
        }
        for(int i=0;i<slices;i++){
            Vector3 centre=Vector3.Lerp(start,end,(i+.5f)/slices);
            for(int j=0;j<sides;j++){
                int k=(j+1)%sides;
                Vector3 inMid=(inner[i,j]+inner[i+1,k])*.5f,outMid=(points[outerIndex[i,j]]+points[outerIndex[i+1,k]])*.5f;
                Face(innerIndex[i,j],innerIndex[i+1,j],innerIndex[i+1,k],innerIndex[i,k],centre-inMid);
                Face(outerIndex[i,j],outerIndex[i+1,j],outerIndex[i+1,k],outerIndex[i,k],Vector3.ProjectOnPlane(outMid-centre,along));
            }
        }
        // Each mouth: a short countersink that steers a fish into the bore, then a rounded lip
        // that curves back to the hull.
        foreach(int i in new[]{0,slices}){
            Vector3 facing=i==0?-along:along;
            Vector3 mouth=i==0?start:end;
            var rings=new int[5,sides];
            for(int j=0;j<sides;j++){
                Vector3 lip=inner[i,j],rim=points[outerIndex[i,j]];
                Vector3 radial=Vector3.ProjectOnPlane(lip-mouth,along).normalized;
                Vector3 sink=lip+radial*.16f+facing*.08f;
                rings[0,j]=Add(lip,Color.Lerp(cavity,pale,.5f));
                rings[1,j]=Add(sink,Color.Lerp(baseColor,pale,.55f));
                for(int r=1;r<=2;r++){
                    float t=r/3f;
                    Vector3 p=Vector3.Lerp(sink,rim,t)+facing*(.22f*Mathf.Sin(Mathf.PI*t));
                    rings[r+1,j]=Add(p,Color.Lerp(Color.Lerp(baseColor,pale,.5f),warm,.25f*r)*Range(random,.92f,1.06f));
                }
                rings[4,j]=outerIndex[i,j];
            }
            for(int r=0;r<4;r++)
                for(int j=0;j<sides;j++){int k=(j+1)%sides;Face(rings[r,j],rings[r+1,j],rings[r+1,k],rings[r,k],facing);}
        }

        GameObject outcrop=Model(SwimThroughName,rock.Finish("Shelter swim-through rock"),rockMaterial,parent);
        AddReefCollider(outcrop);
        Vector3 top=Vector3.Lerp(start,end,.55f)+Vector3.up*1.12f;
        GameObject fan=Model("Branching sea fan",MakeSeaFan(1.15f,random),fanMaterial,parent);
        fan.transform.localPosition=top;
        fan.transform.localRotation=Quaternion.Euler(0,Range(random,-20,20),Range(random,-8,8));
        AddReefCollider(fan);
    }

    static void BuildReefLandmarks(Transform parent, Material rockMaterial, Material[] coralMaterials)
    {
        var random = new System.Random(5561);
        // Cliffs frame the sandy hunting corridor. Their bases stay outside the first-meal route.
        AddLimestoneRidge(parent, rockMaterial, new Vector2(-9.6f,-1.2f), new Vector2(2.6f,3.3f), 4.4f, -.74f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(-12.2f,3.1f), new Vector2(3.4f,2.9f), 5.4f, .48f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(9.4f,4.2f), new Vector2(2.8f,3.6f), 5.0f, -.55f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(13.8f,8.5f), new Vector2(3.9f,2.8f), 6.1f, .77f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(-16.4f,17.1f), new Vector2(3.7f,3.3f), 7.6f, .33f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(9.6f,24.6f), new Vector2(3.4f,4.6f), 8.2f, -.79f, random);
        AddLimestoneRidge(parent, rockMaterial, new Vector2(2.0f,32.4f), new Vector2(3.7f,3.1f), 7.0f, .66f, random);

        var fanSites = new[]
        {
            new Vector3(-5.9f,.12f,-7.2f), new Vector3(5.6f,.09f,-7.7f),
            new Vector3(-7.8f,.12f,-2.3f), new Vector3(7.2f,.18f,-1.9f),
            new Vector3(7.6f,.38f,3.9f), new Vector3(-8.6f,.17f,5.2f),
            new Vector3(-10.4f,.31f,9.7f), new Vector3(10.4f,.24f,11.6f),
            new Vector3(-14.0f,.28f,16.2f), new Vector3(8.2f,.23f,21.9f)
        };
        for (int i = 0; i < fanSites.Length; i++)
        {
            Vector3 site = fanSites[i];
            site.y += Bed(site.x,site.z);
            GameObject fan = Model("Branching sea fan",MakeSeaFan(Range(random,.85f,1.7f),random),
                coralMaterials[(i * 2 + 3) % coralMaterials.Length],parent);
            fan.transform.localPosition = site;
            fan.transform.localRotation = Quaternion.Euler(0,Range(random,-53,53),Range(random,-13,13));
            AddReefCollider(fan);
        }
    }

    static void AddLimestoneRidge(Transform parent, Material material, Vector2 site, Vector2 radius, float height,
        float lean, System.Random random)
    {
        var rock = new ReefMesh();
        const int rings = 12, sides = 20;
        float[] profile = { .91f, 1, .82f, .90f, .72f, .77f, .59f, .72f, .62f, .63f, .44f, .28f };
        float[] ribs = new float[sides];
        for (int side = 0; side < sides; side++) ribs[side] = Range(random,.71f,1.27f);
        float phase = Range(random,0,Mathf.PI * 2);
        Color baseColor = Tint("435057"), warm = Tint("9A8C78"), pale = Tint("A9B5A7");
        for (int ring = 0; ring < rings; ring++)
        {
            float t = ring / (float)(rings - 1);
            Color stratum = Color.Lerp(baseColor,ring % 3 == 1 ? warm : pale,.27f + .62f * t);
            for (int side = 0; side < sides; side++)
            {
                float angle = side * Mathf.PI * 2 / sides;
                float outline = profile[ring] * ribs[side] * (1 + .13f * Mathf.Sin(angle * 3 + phase + ring * .82f));
                float x = Mathf.Cos(angle) * outline * radius.x + lean * t;
                float z = Mathf.Sin(angle) * outline * radius.y + Mathf.Sin(phase) * t * .66f;
                float y = t * height + Mathf.Sin(angle + phase) * Mathf.Sin(t * 2) * .45f;
                rock.Vertex(new Vector3(x,y,z),stratum * Range(random,.86f,1.09f));
                if (ring > 0)
                {
                    int next = (side + 1) % sides;
                    rock.Quad((ring-1)*sides+side,ring*sides+side,ring*sides+next,(ring-1)*sides+next);
                }
            }
        }
        int crown = rock.Vertex(new Vector3(lean,height+.16f,Mathf.Sin(phase)*.66f),pale);
        for (int side = 0; side < sides; side++)
            rock.Tri((rings-1)*sides+side,crown,(rings-1)*sides+(side+1)%sides);

        GameObject ridge = Model("Layered Andaman limestone",rock.Finish("Layered limestone"),material,parent);
        ridge.transform.localPosition = new Vector3(site.x,Bed(site.x,site.y)-.47f,site.y);
        ridge.transform.localRotation = Quaternion.Euler(0,Range(random,-38,38),0);
        AddReefCollider(ridge);
    }

    static Mesh MakeSeaFan(float size, System.Random random)
    {
        var fan = new ReefMesh();
        Color rootTint = Tint("684055"), tipTint = Tint("FDC4A0");
        Vector3 root = Vector3.zero, fork = new Vector3(.07f,.31f,0)*size;
        fan.Limb(root,fork,size*.075f,size*.047f,rootTint,tipTint,7);
        for (int branch = -3; branch <= 3; branch++)
        {
            float spread = branch / 3f;
            Vector3 elbow = fork + new Vector3(spread*.42f,.30f,Range(random,-.15f,.15f))*size;
            Vector3 end = fork + new Vector3(spread*.83f,.87f-.30f*Mathf.Abs(spread),Range(random,-.17f,.17f))*size;
            fan.Limb(fork,elbow,size*.041f,size*.025f,rootTint,tipTint,6);
            fan.Limb(elbow,end,size*.025f,size*.010f,rootTint,tipTint,6);
            for (int twig = 1; twig <= 4; twig++)
            {
                Vector3 joint = Vector3.Lerp(elbow,end,twig*.19f);
                for (int side = -1; side <= 1; side += 2)
                {
                    Vector3 tip = joint + new Vector3(side*(.20f-twig*.024f),.22f-twig*.021f,Range(random,-.06f,.08f))*size;
                    fan.Limb(joint,tip,size*.014f,size*.004f,rootTint,tipTint,5);
                }
            }
        }
        return fan.Finish("Sea fan branches");
    }

    static void AddReefCollider(GameObject solid)
    {
        solid.layer = ReefLayer;
        solid.AddComponent<MeshCollider>().sharedMesh = solid.GetComponent<MeshFilter>().sharedMesh;
    }

    static void BuildReefGlow(Vector2[] formations){
        var glints=new ReefMesh();
        var random=new System.Random(483);
        Color[] colors={Tint("73FEFF"),Tint("FF83E0"),Tint("FFD078")};
        for(int group=0;group<formations.Length;group++){
            for(int mote=0;mote<12;mote++){
                float angle=Range(random,0,Mathf.PI*2),offset=Range(random,.85f,3.8f);
                float x=formations[group].x+Mathf.Cos(angle)*offset;
                float z=formations[group].y+Mathf.Sin(angle)*offset;
                float size=Range(random,.034f,.083f);
                var center=new Vector3(x,Bed(x,z)+Range(random,.4f,1.9f),z);
                Color color=colors[(mote+group)%colors.Length];
                int a=glints.Vertex(center,color,-size,-size),b=glints.Vertex(center,color,size,-size);
                int c=glints.Vertex(center,color,size,size),d=glints.Vertex(center,color,-size,size);
                glints.Quad(a,b,c,d);
            }
        }
        var material=new Material(Resources.Load<Shader>("ReefGlow"));
        Model("Glowing reef plankton",glints.Finish("Reef plankton"),material);
    }

    static void Place(GameObject asset,Material material,Transform parent,float x,float z,float size,float sink,System.Random random){
        if(!asset)return;
        var instance=Object.Instantiate(asset,parent);
        instance.name=asset.name;
        instance.transform.localPosition=new Vector3(x,Bed(x,z)+sink,z);
        instance.transform.localRotation=Quaternion.Euler(0,Range(random,0,360),0);
        instance.transform.localScale=Vector3.one*size;
        foreach(var renderer in instance.GetComponentsInChildren<MeshRenderer>()){
            renderer.sharedMaterial=material;
            if(material.GetFloat("_Current")>0){
                renderer.shadowCastingMode=UnityEngine.Rendering.ShadowCastingMode.Off;
            }else{
                var filter=renderer.GetComponent<MeshFilter>();
                if(!filter||!filter.sharedMesh)continue;
                AddReefCollider(renderer.gameObject);
            }
        }
    }

    static void BuildWater(){
        var surface=new ReefMesh();
        const int samples = 65;
        for (int z = 0; z < samples; z++)
        for (int x = 0; x < samples; x++)
        {
            int vertex = surface.Vertex(new Vector3(x * 108f / (samples - 1) - 54,1,z * 108f / (samples - 1) - 54),Color.white);
            if (x > 0 && z > 0) surface.Quad(vertex-samples-1,vertex-1,vertex,vertex-samples);
        }
        Model("Refracted water surface",surface.Finish("Nursery water surface"),new Material(Resources.Load<Shader>("WaterSurface")));

    }

    static void AddMarineSnow(){
        var obj=new GameObject("Marine snow");
        obj.transform.position=new Vector3(0,-4.8f,0);
        var particles=obj.AddComponent<ParticleSystem>();
        particles.Stop(true,ParticleSystemStopBehavior.StopEmittingAndClear);
        particles.useAutoRandomSeed=false;
        particles.randomSeed=194;
        var main=particles.main;
        main.loop=true;
        main.duration=18;
        main.prewarm=true;
        main.startLifetime=new ParticleSystem.MinMaxCurve(10,18);
        main.startSpeed=0;
        main.startSize=new ParticleSystem.MinMaxCurve(.012f,.046f);
        main.startColor=new Color(.73f,.86f,.76f,.23f);
        main.maxParticles=1700;
        var shape=particles.shape;
        shape.shapeType=ParticleSystemShapeType.Box;
        shape.scale=new Vector3(78,11,78);
        var emission=particles.emission;
        emission.rateOverTime=115;
        var drift=particles.velocityOverLifetime;
        drift.enabled=true;
        drift.x=new ParticleSystem.MinMaxCurve(.035f,.11f);
        drift.y=new ParticleSystem.MinMaxCurve(-.035f,.03f);
        drift.z=new ParticleSystem.MinMaxCurve(.015f,.065f);
        var renderer=obj.GetComponent<ParticleSystemRenderer>();
        renderer.sharedMaterial=new Material(Resources.Load<Shader>("Plume"));
        renderer.maxParticleSize=.009f;
        particles.Play();
    }
}

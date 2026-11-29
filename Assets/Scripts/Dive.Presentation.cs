using System.Collections.Generic;
using UnityEngine;
using Mode = GameSession.State;
using Morsel = FoodSystem.Piece;

public sealed partial class Dive
{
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

    bool TryProjectFirstMeal(Vector3 location, out Vector3 point)
    {
        point = cam.WorldToViewportPoint(location);
        return point.z > 0 && point.x >= .04f && point.x <= .96f && point.y >= .08f && point.y <= .92f
            && !LagoonWorld.BlocksSight(cam.transform.position, location);
    }

    void DrawFirstMealMarker(Vector3 point, float width, float height)
    {
        float x = point.x * width, y = (1 - point.y) * height - 18;
        Framed(new Rect(x - 7, y - 7, 14, 14), DeepGlass, Mint, 7);
        Rounded(new Rect(x - 1, y + 7, 2, 5), Mint, 1);
    }

    static readonly Color DeepGlass = new Color(.025f, .055f, .071f, .96f);
    static readonly Color Pale = new Color(.93f, .97f, .98f);
    static readonly Color SoftText = new Color(.63f, .77f, .80f);
    static readonly Color Mint = new Color(.47f, .95f, .83f);
    static readonly Color Amber = new Color(1f, .73f, .46f);
    static readonly Color Panel = new Color(.046f, .091f, .111f, .94f);
    static readonly Color Edge = new Color(.19f, .35f, .39f, .92f);
    static readonly Color GrowthColor = new Color(.62f, .80f, 1f);
    Texture2D backdrop;

    void Rounded(Rect rect, Color color, float radius = 10)
    {
        GUI.DrawTexture(rect, Texture2D.whiteTexture, ScaleMode.StretchToFill, true, 0, color, 0, radius);
    }

    void Framed(Rect rect, Color fill, Color border, float radius = 10)
    {
        Rounded(rect, border, radius);
        Rounded(new Rect(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2), fill, radius - 1);
    }

    void Backdrop(float width, float height)
    {
        if (!backdrop)
        {
            backdrop = new Texture2D(96, 1, TextureFormat.RGBA32, false);
            backdrop.wrapMode = TextureWrapMode.Clamp;
            for (int i = 0; i < 96; i++)
            {
                float fade = 1 - Mathf.SmoothStep(0, 1, i / 95f);
                backdrop.SetPixel(i, 0, new Color(.012f, .031f, .048f, fade * .98f));
            }
            backdrop.Apply(false, true);
        }
        float solid = width * .31f;
        Fill(new Rect(0, 0, width, height), new Color(.008f, .027f, .039f, .12f));
        Fill(new Rect(0, 0, solid, height), new Color(.012f, .031f, .048f, .98f));
        GUI.DrawTexture(new Rect(solid, 0, width * .42f, height), backdrop);
    }

    void ReleasePresentation()
    {
        if (backdrop) Destroy(backdrop);
        if (tooth) Destroy(tooth);
    }

    bool Action(Rect rect, string title, Color accent, bool primary)
    {
        bool hover = rect.Contains(Event.current.mousePosition);
        if (primary)
            Rounded(rect, Color.Lerp(accent, Pale, hover ? .23f : 0), 9);
        else
            Framed(rect, hover ? new Color(.08f, .16f, .19f) : Panel, Edge, 9);
        Text(rect.x + 14, rect.y, rect.width - 28, rect.height, title, 16, primary ? DeepGlass : Pale, true);
        return GUI.Button(rect, GUIContent.none, GUIStyle.none);
    }

    void ModeTab(Rect rect, DiveMode option, string title)
    {
        bool selected = selectedMode == option;
        if (selected) Framed(rect, new Color(.10f, .23f, .25f), Mint, 8);
        else if (rect.Contains(Event.current.mousePosition)) Rounded(rect, Panel, 8);
        Text(rect.x + 13, rect.y, rect.width - 26, rect.height, title, 15, selected ? Mint : SoftText, true);
        if (GUI.Button(rect, GUIContent.none, GUIStyle.none)) selectedMode = option;
    }

    void SpeciesCard(Rect rect, PlayerSpecies choice, string description, Color accent)
    {
        bool selected = highlightedSpecies == choice;
        bool hover = rect.Contains(Event.current.mousePosition);
        Color fill = selected ? new Color(.065f, .16f, .177f, .96f)
            : hover ? new Color(.061f, .123f, .148f, .96f) : Panel;
        Framed(rect, fill, selected ? accent : Edge, 10);
        Rounded(new Rect(rect.x + 14, rect.y + 14, 3, rect.height - 28), selected ? accent : Edge, 2);
        Text(rect.x + 29, rect.y + 9, rect.width - 54, 27, species[(int)choice].displayName, 23, Pale, true);
        Text(rect.x + 29, rect.y + 36, rect.width - 53, 22, description, 15, selected ? accent : SoftText);
        if (GUI.Button(rect, GUIContent.none, GUIStyle.none)) highlightedSpecies = choice;
    }

    void DrawSpeciesPicker(float width, float height)
    {
        Backdrop(width, height);
        const float x = 44;
        float y = (height - 464) * .5f;
        float column = Mathf.Min(405, width * .385f);
        Color accent = highlightedSpecies == PlayerSpecies.Clownfish ? Mint : Amber;

        Text(x, y, column + 7, 66, "FISH UR FOOD", 49, Pale, true);
        Fill(new Rect(x, y + 76, 42, 2), Mint);
        Text(x + 55, y + 64, column - 55, 26, "Nursery Reef", 15, SoftText);
        Rect modes = new Rect(x, y + 105, column, 46);
        Framed(modes, DeepGlass, Edge, 10);
        float tab = (column - 18) / 3;
        ModeTab(new Rect(x + 5, y + 110, tab, 36), DiveMode.FreeSwim, "Free Swim");
        ModeTab(new Rect(x + 9 + tab, y + 110, tab, 36), DiveMode.Timed, "Timed");
        ModeTab(new Rect(x + 13 + tab * 2, y + 110, tab, 36), DiveMode.Nursery, "Nursery");
        string goal = selectedMode == DiveMode.FreeSwim ? "Explore the reef and grow at your own pace."
            : selectedMode == DiveMode.Timed ? "Reach stage 4 within ten minutes." : "Raise a brood or claim a den.";
        Text(x, y + 157, column, 27, goal, 15, SoftText);

        SpeciesCard(new Rect(x, y + 203, column, 66), PlayerSpecies.Clownfish, "Plankton forager", Mint);
        SpeciesCard(new Rect(x, y + 279, column, 66), PlayerSpecies.Grouper, "Reef predator", Amber);
        if (Action(new Rect(x, y + 371, column, 53), "Start dive", accent, true)) BeginHighlighted();
        Text(x + column - 70, y + 371, 60, 53, "Enter", 13, DeepGlass, true);
        if (Action(new Rect(x, y + 438, 87, 35), "Exit", Mint, false)) Application.Quit();
    }

    void DrawPause(float width, float height)
    {
        Backdrop(width, height);
        const float x = 44;
        float y = (height - 388) * .5f;
        const float button = 250;
        bool paused = mode == Mode.Paused;
        bool won = mode == Mode.Won;
        string heading = paused ? "Dive paused"
            : rampage != null ? (won ? "Stage 4 reached" : "Time’s up")
            : won ? (RaisesBrood ? "Brood raised" : "Den claimed") : "Dive ended";
        string summary = rampage == null ? $"Stage {level}  ·  {kills} catches"
            : rampage.FreeSwim ? $"Free Swim  ·  Stage {level}"
            : $"{rampage.Score} pts  ·  Stage {rampage.HighestStage}/4";
        Text(x, y, 390, 25, PlayerName, 15, Mint, true);
        Text(x, y + 26, 500, 67, heading, 48, Pale, true);
        Text(x, y + 101, 405, 26, summary, 16, SoftText);
        if (Action(new Rect(x, y + 153, button, 47), paused ? "Resume dive" : "Play again", Mint, true))
        {
            if (paused) session.ResumeOrRetry();
            else session.StartRound();
            return;
        }
        if (Action(new Rect(x, y + 212, button, 43), "Choose species", Mint, false))
        {
            highlightedSpecies = playerSpecies;
            session.ShowSpeciesPicker();
        }
        if (Action(new Rect(x, y + 267, button, 43), "Exit game", Mint, false)) Application.Quit();
        if (paused)
        {
            Text(x, y + 332, 390, 24, "W / S   Swim       Shift   Sprint", 15, SoftText);
            Text(x, y + 359, 455, 24, rampage == null && RaisesBrood
                ? "LMB Bite    RMB Eat    F Tend nursery" : "LMB   Bite       RMB   Eat", 15, SoftText);
        }
    }

    void Track(float x, float y, float width, float value, Color color)
    {
        Rounded(new Rect(x, y, width, 4), Edge, 2);
        float fill = width * Mathf.Clamp01(value);
        if (fill > 0) Rounded(new Rect(x, y, fill, 4), color, 2);
    }

    void DrawRampageHud(float width, float height)
    {
        float panelWidth = rampage.FreeSwim ? 142 : 190;
        float x = width - panelWidth - 24;
        Framed(new Rect(x, 24, panelWidth, 56), DeepGlass, Edge);
        Text(x + 13, 28, panelWidth - 26, 28, (rampage.FreeSwim ? $"Stage {level}" : $"Stage {level}/4"), 19, Pale, true);
        Track(x + 13, 65, panelWidth - 26, rampage.StageProgress, GrowthColor);
        if (rampage.FreeSwim)
        {
            if (freshStartTime > 0) Text(25, height - 100, 220, 24, "Starting over", 15, Pale, true);
            return;
        }

        int seconds = Mathf.CeilToInt(rampage.Remaining);
        Text(x + 110, 28, 68, 28, $"{seconds / 60:00}:{seconds % 60:00}", 17, Mint, true);
        if (rampage.Frenzied) Text(x, 85, panelWidth, 25, $"Frenzy  {Mathf.CeilToInt(rampage.FrenzyRemaining)}s", 15, Amber, true);
        if (rampage.Respawning) Text(25, height - 65, 220, 27, $"Respawn in {Mathf.CeilToInt(rampage.RespawnRemaining)}", 17, Pale, true);
    }

    void Vital(float x, float y, string label, float value, Color color)
    {
        Text(x, y, 65, 20, label, 12, SoftText, true);
        Track(x, y + 24, 65, value, color);
    }

    void DrawVitals(float height)
    {
        const float x = 24;
        float y = height - 68;
        float panelWidth = rampage == null ? 321 : 242;
        Framed(new Rect(x, y, panelWidth, 45), DeepGlass, Edge);
        Color healthColor = Color.Lerp(new Color(1, .53f, .55f), Pale, Mathf.Clamp01(ouch * 1.5f));
        Vital(x + 12, y + 6, "Health", health / PlayerProfile.playerHealth, healthColor);
        Vital(x + 88, y + 6, "Stamina", stamina / 100, Mint);
        Vital(x + 164, y + 6, "Stomach", gut / FoodSystem.StomachCapacity, Amber);
        if (rampage != null) return;

        float growth = RaisesBrood || level == 1 ? digested / GrowthThreshold
            : level == 2 ? Mathf.InverseLerp(PlayerProfile.NutritionForStage(2), GrowthThreshold, digested)
            : denHoldTime / DenHoldRequired;
        if (RaisesBrood && nest == Nest.Eggs) growth = 1 - eggTime / HatchDuration;
        else if (RaisesBrood && level >= 3) growth = broodFed / 3f;
        Vital(x + 240, y + 6, "Growth", growth, nestUnderThreat ? Amber : GrowthColor);
    }

    bool TryFindFirstMealFocus(out Vector3 marker, out Animal target)
    {
        marker = default;
        target = null;
        if (RaisesBrood)
        {
            Morsel patch = food.FindGuidePlankton(hero.position, 8);
            return patch != null && TryProjectFirstMeal(patch.Model.position, out marker);
        }

        float best = 8 * 8;
        foreach (Animal fish in school)
        {
            if (fish.Dead || fish.profile != juvenileChromis) continue;
            Vector3 point = fish.model.position;
            float distance = (point - hero.position).sqrMagnitude;
            if (distance >= best || LagoonWorld.BlocksSight(hero.position, point)
                || !TryProjectFirstMeal(point, out Vector3 projected)) continue;
            target = fish;
            marker = projected;
            best = distance;
        }
        return target != null;
    }

    string FirstMealPrompt(Animal target)
    {
        if (firstMealFeedback > 0) return "First meal";
        if (firstMealComplete || firstMealHintTime <= 0 || freshStartTime > 0 || bite.Active) return null;
        if (nearFood != null || wholePrey != null)
            return FoodSystem.CanStore(gut, SelectedMealAmount) ? "Right click   Eat" : "Stomach full";
        if (RaisesBrood) return "W   Swim toward plankton";
        if (target == null) return "Mouse   Look for small chromis";
        Vector3 mouth = BiteResolver.Mouth(hero, PlayerProfile);
        return BiteResolver.TryGetBiteContact(hero, PlayerProfile, mouth, mouth, target.model, target.profile, out _, out _)
            ? "Left click   Bite" : "W   Swim toward the marked fish";
    }

    void DrawDiveHint(float width, float height, Animal target)
    {
        string prompt = FirstMealPrompt(target);
        Color color = firstMealFeedback > 0 ? Mint : Pale;
        if (firstMealFeedback <= 0 && TryGetShelterGuide(out Vector3 shelter, out bool pursued)
            && (pursued || prompt == null))
        {
            prompt = pursued ? "Predator nearby   Return to shelter" : "Return to shelter";
            color = pursued ? Amber : Mint;
            DrawObjectiveMarker(shelter, width, height, Mint, waypoint: true);
            if (pursued) DrawObjectiveMarker(pursuingShelterThreat.model.position, width, height, Amber);
        }
        if (firstMealFeedback <= 0 && TryGetCatchHint(out string catchHint, out bool contested))
        {
            prompt = catchHint;
            color = contested ? Amber : Mint;
            DrawObjectiveMarker(freeSwimCatch.model.position, width, height, color);
            if (contested) DrawObjectiveMarker(catchRival.model.position, width, height, Amber);
        }
        if (prompt == null) return;
        GUIStyle style = Font(15, color, true);
        float panelWidth = style.CalcSize(new GUIContent(prompt)).x + 28;
        Framed(new Rect(24, height - 114, panelWidth, 34), DeepGlass, Edge, 8);
        GUI.Label(new Rect(38, height - 114, panelWidth - 28, 34), prompt, style);
    }

    bool TryGetCatchHint(out string hint, out bool contested)
    {
        hint = null;
        contested = false;
        if (!HasFreeSwimCatch || bite.Active || freshStartTime > 0) return false;

        Vector3 position = freeSwimCatch.model.position;
        const float hintRange = 6f;
        if ((position - hero.position).sqrMagnitude > hintRange * hintRange || LagoonWorld.BlocksSight(hero.position, position))
            return false;

        contested = catchRival != null && !catchRival.Dead;
        Vector3 mouth = BiteResolver.Mouth(hero, PlayerProfile);
        if (nearFood != null && ReferenceEquals(nearFood.Source, freeSwimCatch))
            hint = FoodSystem.CanStore(gut, SelectedMealAmount) ? "Right click   Eat" : "Stomach full";
        else if (BiteResolver.TryGetBiteContact(hero, PlayerProfile, mouth, mouth, freeSwimCatch.model, freeSwimCatch.profile, out _, out _))
            hint = "Left click   Tear";
        else
            hint = "Swim toward the catch";

        if (contested) hint = "Rival approaching   ·   " + hint;
        return true;
    }

    bool TryGetShelterGuide(out Vector3 shelter, out bool pursued)
    {
        shelter = default;
        pursued = pursuingShelterThreat != null && !pursuingShelterThreat.Dead;
        if (!FreeSwimClownfish || bite.Active || freshStartTime > 0) return false;
        if (!pursued && (!firstMealComplete || returnedToShelter)) return false;
        if (InShelter) return false;

        Vector3 position = hero.position;
        float primaryDistance = (PrimaryShelter - position).sqrMagnitude;
        float reserveDistance = (reserveNest - position).sqrMagnitude;
        shelter = reserveDistance < primaryDistance ? reserveNest : PrimaryShelter;
        const float localGuideRange = 9f;
        return pursued || Mathf.Min(primaryDistance, reserveDistance) <= localGuideRange * localGuideRange;
    }

    void DrawDiveGoals(float width,float height, out Animal guideTarget){
        guideTarget = null;
        if(!bite.Active&&(nearFood!=null||wholePrey!=null)){
            Vector3 mealPosition=nearFood!=null?nearFood.Model.position:wholePrey.model.position;
            Color mealColor=FoodSystem.CanStore(gut, SelectedMealAmount)?Mint:SoftText;
            if (rampage?.FreeSwim == true && !firstMealComplete && firstMealHintTime > 0 &&
                TryProjectFirstMeal(mealPosition, out Vector3 mealMarker))
                DrawFirstMealMarker(mealMarker, width, height);
            else
                DrawObjectiveMarker(mealPosition, width, height, mealColor);
            return;
        }
        if (rampage?.FreeSwim == true)
        {
            if (!firstMealComplete && firstMealHintTime > 0 && !bite.Active &&
                !TryGetCatchHint(out _, out _) &&
                TryFindFirstMealFocus(out Vector3 marker, out guideTarget))
                DrawFirstMealMarker(marker, width, height);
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

    void OnGUI()
    {
        if (session == null) return;
        float scale = Mathf.Min(Screen.width / 1120f, Screen.height / 640f);
        Matrix4x4 previous = GUI.matrix;
        GUI.matrix = Matrix4x4.Scale(new Vector3(scale, scale, 1));
        try
        {
            float width = Screen.width / scale;
            float height = Screen.height / scale;
            if (mode == Mode.Title) { DrawSpeciesPicker(width, height); return; }
            if (mode != Mode.Dive) { DrawPause(width, height); return; }
            if (Event.current.type != EventType.Repaint) return;

            if (rampage != null) DrawRampageHud(width, height);
            if (rampage?.Respawning == true) return;
            DrawDiveGoals(width, height, out Animal target);
            DrawBiteFeedback(width, height);
            DrawVitals(height);
            if (rampage?.FreeSwim == true) DrawDiveHint(width, height, target);
        }
        finally { GUI.matrix = previous; }
    }
}

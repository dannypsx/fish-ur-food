using UnityEngine;

public sealed class ReefAudio : MonoBehaviour {
    const int SampleRate=24000;
    AudioSource current,wake,pulse,cues;
    AudioClip growth,hatch,rival;
    float currentVolume,wakeVolume,pulseVolume;

    void Awake() {
        current=StartLoop(CreateLoop("Reef current",12,.78f,17));
        wake=StartLoop(CreateLoop("Swimming wake",4,2.8f,19));
        pulse=StartLoop(CreatePulse());
        cues=gameObject.AddComponent<AudioSource>();
        growth=CreateCue("Growth",new[]{220f,329.63f,440f});
        hatch=CreateCue("Nest milestone",new[]{261.63f,392f,523.25f});
        rival=CreateCue("Reef rival approaches",new[]{147f,110f,73.5f});
    }

    AudioSource StartLoop(AudioClip clip) {
        var source=gameObject.AddComponent<AudioSource>();
        source.clip=clip;
        source.volume=0;
        source.loop=true;
        source.Play();
        return source;
    }

    public void SetMix(float depth,float speed,float health,bool quiet) {
        float deep=Mathf.InverseLerp(1,12,depth);
        float swimming=Mathf.InverseLerp(.2f,7,speed);
        float tension=Mathf.InverseLerp(40,12,health);
        float blend=1-Mathf.Exp(-Time.unscaledDeltaTime*4);
        currentVolume=Mathf.Lerp(currentVolume,quiet?.17f:Mathf.Lerp(.30f,.48f,deep),blend);
        wakeVolume=Mathf.Lerp(wakeVolume,quiet?0:.30f*swimming,blend);
        pulseVolume=Mathf.Lerp(pulseVolume,quiet?0:.32f*tension,blend);
        current.volume=currentVolume;
        wake.volume=wakeVolume;
        pulse.volume=pulseVolume;
        wake.pitch=Mathf.Lerp(.73f,1.27f,swimming);
    }

    public void PlayGrowth() { cues.PlayOneShot(growth,.72f); }
    public void PlayNestCue() { cues.PlayOneShot(hatch,.72f); }
    public void PlayRivalCue() { cues.PlayOneShot(rival,.72f); }

    static AudioClip CreateLoop(string name,int seconds,float brightness,int seed) {
        var random=new System.Random(seed);
        const int tones=28;
        var frequencies=new float[tones];
        var phases=new float[tones];
        var pan=new float[tones];
        for(int i=0;i<tones;i++){
            frequencies[i]=Mathf.Round((29+i*i*.48f*brightness+(float)random.NextDouble()*21)*seconds)/seconds;
            phases[i]=(float)random.NextDouble()*Mathf.PI*2;
            pan[i]=(float)random.NextDouble()*.6f-.3f;
        }
        int frames=seconds*SampleRate;
        var samples=new float[frames*2];
        for(int i=0;i<frames;i++){
            float time=i/(float)SampleRate;
            float cycle=time/seconds*Mathf.PI*2;
            float left=0,right=0;
            for(int j=0;j<tones;j++){
                float modulation=.62f+.38f*Mathf.Sin(cycle*(j%3+1)+phases[j]);
                float wave=Mathf.Sin(Mathf.PI*2*time*frequencies[j]+phases[j])*modulation;
                float voice=wave*(.082f/Mathf.Sqrt(1+j*.25f));
                left+=voice*(1-pan[j]);
                right+=voice*(1+pan[j]);
            }
            samples[i*2]=left;
            samples[i*2+1]=right;
        }
        return Clip(name,samples,2);
    }

    static AudioClip CreatePulse() {
        var samples=new float[(int)(SampleRate*1.2f)];
        for(int i=0;i<samples.Length;i++){
            float t=i/(float)SampleRate;
            samples[i]=Beat(t,0,.65f)+Beat(t,.19f,.44f);
        }
        return Clip("Low health heartbeat",samples,1);
    }

    static float Beat(float time,float start,float volume) {
        float age=time-start;
        if(age<0||age>.34f)return 0;
        return Mathf.Sin(age*58*Mathf.PI*2)*Mathf.SmoothStep(0,1,age*90)
               *Mathf.Exp(-age*17)*(1-age/.34f)*volume;
    }

    static AudioClip CreateCue(string name,float[] notes) {
        var samples=new float[SampleRate];
        for(int i=0;i<samples.Length;i++){
            float time=i/(float)SampleRate;
            for(int note=0;note<notes.Length;note++){
                float age=time-note*.095f;
                if(age<0)continue;
                float envelope=Mathf.SmoothStep(0,1,age*32)*Mathf.Exp(-age*5.5f)*(1-time);
                samples[i]+=(Mathf.Sin(age*notes[note]*Mathf.PI*2)*.19f+
                             Mathf.Sin(age*notes[note]*Mathf.PI*4)*.033f)*envelope;
            }
        }
        return Clip(name,samples,1);
    }

    static AudioClip Clip(string name,float[] samples,int channels) {
        AudioClip clip=AudioClip.Create(name,samples.Length/channels,channels,SampleRate,false);
        clip.SetData(samples,0);
        return clip;
    }

    void OnDestroy() {
        Destroy(current.clip);
        Destroy(wake.clip);
        Destroy(pulse.clip);
        Destroy(growth);
        Destroy(hatch);
        Destroy(rival);
    }
}

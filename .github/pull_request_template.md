## สิ่งที่เปลี่ยน

อธิบายผลที่ผู้เล่นหรือทีมจะเห็น และเชื่อม Issue + Milestone (`v0.2`–`v1.0`) ด้วย `Closes #...` หรือ `Refs #...`

## วิธีทดสอบ (UE 5.8)

1. ระบุ Milestone/Phase และคอมมิตของบิลด์ที่ใช้ทดสอบ
2. ระบุคำสั่งที่ใช้ตรวจสอบ เช่น `build_and_verify.ps1` พร้อมผล `BUILD_EXIT=0` และจำนวน Smoke Suites (`SMOKE_EXIT=0`)

## หลักฐานและขอบเขต

แนบภาพ Real-GPU Capture (`1280×720` ทั้ง EN และ ไทย) หรือคลิปสำหรับงานภาพ UI แสง หรือแอนิเมชัน

- [ ] คอมไพล์ UE 5.8 ผ่านสะอาด (`BUILD_EXIT=0`, ไม่มี `C4458` shadowing)
- [ ] รัน `-NurserySmoke` ผ่านครบทุก Suite (`SMOKE_EXIT=0`)
- [ ] ตรวจข้อความภาษาไทย HarfBuzz แล้วว่าไม่มีสระหรือวรรณยุกต์ซ้อน (ถ้าแตะ UI/HUD)
- [ ] ตรวจ `git status` แล้วว่าไม่ติด `Build/`, `Saved/`, `Intermediate/` หรือ `Unreal/NurseryPreview 5.8/`

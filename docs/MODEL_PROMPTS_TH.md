# คู่มือสร้างโมเดลสัตว์ทะเล FISH UR FOOD

ใช้เอกสารนี้ส่งบรีฟให้คนทำโมเดลหรือสร้างภาพอ้างอิงด้วย AI สำหรับแมพอันดามัน มีพรอมป์ภาษาอังกฤษครบ 11 ชนิดตาม [เอกสารออกแบบเกม](../ANDAMAN_GAME_DESIGN_TH.md) งานแรกคือปลาการ์ตูนส้มขาวกับปลากะรังจุดฟ้าที่ผู้เล่นจะเห็นจากกล้องตามหลังตลอดเวลา จากนั้นทำปลาขี้ตังเบ็ดลายและฝูงโครมิสเพื่อทดสอบความชัดของทรงตอนอยู่รวมกัน

## 1. ทำภาพอ้างอิงก่อนปั้น

1. เปิดลิงก์ชนิดจริงท้ายบรีฟ เลือกภาพตัวเต็มวัยที่เห็นด้านข้างและครีบครบ ใช้ภาพจากตัวเดียวกันหลายมุมเมื่อหาได้ กำหนดตัวอย่างตัวหลักหนึ่งตัวเพื่อให้สีและสัดส่วนไปทางเดียวกัน จด URL เครดิต และสิทธิ์ของภาพที่นำไปใช้ในงานจริง
2. คัดลอกกล่องกลางด้านล่าง ต่อด้วยกล่องประจำชนิด แล้วสร้างภาพด้านข้างก่อน เมื่ออนุมัติทรงแล้ว ใช้ภาพนั้นเป็น reference input เพื่อสร้างมุมบน หน้า ท้อง และมุมเฉียง หากเครื่องมือทำแผ่นหลายมุมแล้วครีบหรือแถบสีเปลี่ยนตำแหน่ง ให้สร้างทีละมุมด้วยภาพด้านข้างเดิม
3. วางภาพอ้างอิงใน Blender แล้วขีดแนวแกนลำตัว แนวตา ปลายปาก โคนครีบ และโคนหาง ใช้ภาพถ่ายตรวจสัดส่วนอีกครั้ง โดยเฉพาะครีบเล็ก ร่องเหงือก และลายซ้ายขวา ปิดวัสดุดูเป็นเงาดำและหมุนสามมุมก่อนเก็บรายละเอียด
4. หากใช้เครื่องมือ text-to-3D ให้ส่งภาพด้านข้างที่ผ่านการตรวจพร้อมคำบรรยายประจำชนิด แล้วเติมคำสั่งด้านล่างสำหรับ mesh นำเข้า Blender เพื่อตรวจหน้า mesh ครีบ ช่องปาก UV และทิศทางการบิดก่อนส่งต่อ

**พรอมป์กลางสำหรับภาพอ้างอิง**

```text
Create a photorealistic marine-anatomy reference for an original real-time
underwater game character. Use the exact species and adult appearance below.
Start with a full-body left orthographic profile, snout pointing left. Keep
the body straight, mouth naturally closed and fins in a relaxed swimming
position. Show every fin tip and the full tail. Neutral light-gray background,
soft neutral white lighting, accurate silhouette, natural non-emissive colors.
For subsequent views use the same individual, body length, fin landmarks and
markings. Render requested angles separately: right side, top, front, underside,
or rear three-quarter (game camera). Avoid perspective distortion on ortho
views, undersea color cast, coral, bubbles, glow, text, logos and extra animals.
```

**ส่วนเสริมสำหรับเครื่องมือสร้าง mesh**

```text
Create one complete 3D animal in a straight neutral swimming pose. Build
species-accurate geometry with a continuous body and intact thin fins. Keep
the eyes and movable lower jaw separable where supported. Use editable UVs
and unlit base-color data. Preserve the real profile, dorsal width and fin
attachment points in all views. Export an editable mesh and textures when
supported. Exclude the environment, base, props and baked lighting.
```

**ส่วนเสริมสำหรับภาพโชว์ในน้ำ** ใช้หลังล็อกทรงและลายแล้ว เพื่อเทียบว่ามองเห็นตัวสัตว์ชัดจากกล้องเกมแค่ไหน

```text
Render the approved individual in an original Andaman reef scene. Use a
rear three-quarter game-camera angle, soft surface light from above, moving
caustics and blue-green distance haze. Keep natural pigment, roughness,
eye size, fins and silhouette consistent with the approved reference. Use
subtle rim light to separate the animal from the reef. Keep coral out of the
animal silhouette and avoid blown highlights or neon-colored skin.
```

## 2. บรีฟและพรอมป์ประจำชนิด

### 01 · ปลาการ์ตูนส้มขาว — Amphiprion ocellaris

```text
Adult Amphiprion ocellaris, orange ocellaris clownfish. Laterally compressed
oval body with a blunt rounded snout, small mouth, and gently rounded tail.
Warm tangerine skin with subtle fine scales. Exactly three opaque ivory-white
bands: immediately behind the eye, midbody with a forward-facing bulge on the
flank, and at the caudal peduncle. Use thin black borders on the white bands
and restrained dark margins on the orange fins. Keep natural-sized dark eyes
and thin orange fin membranes with delicate rays. No oversized eyes, purple
body, broad black fields or extra white patches.
```

- **ขึ้นทรง** เริ่มจากลำตัวรูปไข่ที่แบนด้านข้าง เมื่อมองหน้าจะเห็นแก้มและความหนาช่วงโคนครีบอก ดึงขอบครีบให้บาง วางแถบขาวโดยอ้างตำแหน่งตา ครีบหลัง และโคนหาง เก็บลายบนครีบเป็นส่วนของวัสดุครีบ
- **เตรียมขยับ** แยกตาและขากรรไกรล่าง ทำท่าว่ายประจำที่ด้วยครีบอกสลับเบา ๆ และท่าจิกอาหารเปิดปากสั้น ๆ ทดสอบตอนตัวโยกโดยให้แถบสีเคลื่อนตามหนังโดยไม่ยืดผิดรูป
- **ตรวจภาพ** กล้องตามหลังต้องยังเห็นแถบโคนหางและขอบครีบสีเข้ม เปิดปากแล้วแถบหลังตาต้องอยู่ที่เดิม [Florida Museum](https://www.floridamuseum.ufl.edu/discover-fish/species-profiles/clown-anemonefish/)

### 02 · ปลากะรังจุดฟ้า — Cephalopholis miniata

ส่วนนี้เป็นบรีฟสั้นสำหรับทำภาพอ้างอิง ถ้าจะทำโมเดลใน Blender ให้ใช้ prompt ฉบับเต็มที่ [prompts/BLENDER_GROUPER_PROMPT.md](prompts/BLENDER_GROUPER_PROMPT.md)

```text
Adult Cephalopholis miniata, coral hind reef grouper. Robust oblong body,
large head, thick lips, large oblique mouth with the lower jaw slightly
projecting, and a rounded tail. Continuous dorsal fin with a low notched
spiny front and a taller rounded soft rear. Saturated orange-red to scarlet
skin densely covered with small cyan-blue spots, each with a thin dark-blue
ring, across the head, body, dorsal, anal and caudal fins, with thin blue fin
margins. Plain orange-red pectoral and pelvic fins. Keep the spots small,
crisp and non-emissive. Salmon-pink mouth interior with fine white needle
teeth and visible gill arches.
```

- **ขึ้นทรง** ให้หัวกว้างจากมุมบนและเห็นความหนาของริมฝีปากจากมุมเฉียง วาง loop รอบริมฝีปากและแก้ม ปั้นช่องปากและฟันตามภาพอ้างอิงสำหรับช็อตงับ วางจุดฟ้าให้เล็กและกระจายบนหัวกับลำตัว ความสว่างของจุดมาจากเม็ดสีและผิวสะท้อนแสง
- **เตรียมขยับ** ทำท่ากลาง ปากเปิดเตรียมงับ ปิดงับ และคืนท่ากลาง ให้แก้มและฝาปิดเหงือกขยับตามจังหวะอ้าเล็กน้อย ตั้ง marker `Mouth` ที่แนวปากและทดสอบช่วงปากปิดกับคนทำระบบกัด
- **ตรวจภาพ** ภาพมุมบนต้องเห็นหัวกว้าง ภาพฉากเงาต้องยังแยกปาก หาง และจุดเล็ก ๆ ได้ ทดลองงับจากกล้องเล่นจริงเพื่อตรวจริมฝีปาก ฟัน และเนื้อด้านในปากทะลุผ่านกัน [FishBase](https://www.fishbase.se/summary/Cephalopholis-miniata.html)

### 03 · ปลาขี้ตังเบ็ดลาย — Acanthurus triostegus

```text
Adult Acanthurus triostegus, convict surgeonfish. Tall laterally compressed
oval body, steep forehead, high-set eye, small grazing mouth, low continuous
dorsal and anal fins, and a concave tail edge. Pale ivory to greenish-gray
base with narrow charcoal bars, including the bar through the eye. Use the
reference specimen for the complete six-bar layout including rear markings.
Tiny folded caudal-peduncle spine sits in a shallow groove. Low-saturation
fins and very fine scale texture.
```

- **ขึ้นทรง** ทำภาพหน้าและด้านข้างคู่กันเพื่อคุมความบางของตัว ผิวกระดูกงูใกล้หางให้เป็นรายละเอียดเล็ก ใช้แถบดำผ่านตากับแถบลำตัวเพื่ออ่านชนิดจากระยะไกล
- **เตรียมขยับ** ว่ายฝูงด้วยท่าครีบอกและหางเบา ๆ ทำคลิปเล็มสาหร่ายที่หัวก้มและปากขยับสั้น ก่อนเงยกลับมาว่าย
- **ตรวจภาพ** ลองวางหลายตัวบนพื้นหลังน้ำสีฟ้า แถบดำยังแยกจากกันได้ใน LOD ฝูง [Fishes of Australia](https://fishesofaustralia.net.au/home/species/2191)

### 04 · โครมิสเขียวฟ้า — Chromis viridis

```text
Adult Chromis viridis, blue-green reef chromis. Compact small damselfish with
a narrow rear peduncle, clearly forked tail, small terminal mouth and a soft
oval profile. Pearly aquamarine sides with a blue-green dorsal sheen and
paler underside, translucent sea-glass fins, subtle reflections on fine scales.
Keep the pectoral fin base clean without a dark axillary blotch. No bold bars
or large contrasting patches. Use natural restrained iridescence.
```

- **ขึ้นทรง** ใส่ความหนาช่วงอกและลดลงที่โคนหาง เก็บรอยเว้าของหางด้วย geometry เพราะเห็นชัดในเงา จุดเหลือบเขียวฟ้าใช้วัสดุและแสงฉากช่วย
- **เตรียมขยับ** ท่าลอยเหนือปะการังใช้ครีบอกเร็วเบา ๆ ท่าตกใจลงซอกใช้หางเร่งสั้น ทำให้สลับเฟสคลิปได้เมื่อรวมฝูง
- **ตรวจภาพ** วางหลายตัวข้างปะการังกิ่ง เงาหางแยกและเฉดอมเขียวต้องยังอ่านได้โดยลดรายละเอียดเกล็ดลง [Fishes of Australia](https://fishesofaustralia.net.au/home/species/329)

### 05 · ปลาพยาบาลแถบฟ้า — Labroides dimidiatus

```text
Adult Labroides dimidiatus, bluestreak cleaner wrasse. Slim long reef wrasse
with a small pointed snout, tiny mouth, low extended dorsal fin and modest
tail. Pale cream anterior head and a vivid cool blue posterior. A single
broad dark lateral band runs from the snout through the eye to the tail,
expanding toward the rear. Fine clean transitions between cream, cyan and
black pigment. Adult markings throughout. No luminous lines or adult and
juvenile patterns mixed on the same fish.
```

- **ขึ้นทรง** คุมความเรียวตั้งแต่โคนหัวถึงหาง ทาสีจากปลายปากผ่านดวงตาไปถึงท้ายตัว ให้ลายอ่านต่อเนื่องข้าม seam ของ UV
- **เตรียมขยับ** ทำท่าลอยอยู่หน้าปลาที่มาใช้จุดทำความสะอาดและจิกสั้น ๆ แบบหมุนหัวเข้าหาด้านข้าง ลองคลิปเดียวกับปลาลูกค้าทรงสูงและทรงยาว
- **ตรวจภาพ** ย่อโมเดลไปอยู่ข้างกระเบนหรือปลากะรังแล้วลายดำยังต่อเนื่อง และทรงยังเรียวกว่าโครมิส [Fishes of Australia](https://fishesofaustralia.net.au/home/species/250)

### 06 · ปลากะพงลายฟ้า — Lutjanus kasmira

```text
Adult Lutjanus kasmira, common bluestripe snapper. Moderately deep tapered reef
fish with sloping head, pointed snout, firmer angular dorsal silhouette and
slightly notched tail. Rich golden-yellow sides with exactly four narrow
electric-blue longitudinal stripes along each side, following the photo
reference from the head toward the rear. Paler whitish lower belly and
yellow fins. The colored stripes are pigment under natural light, with fine
scale breakup and intact edges.
```

- **ขึ้นทรง** ปั้นช่วงหัวลาดและโคนหางแข็งแรง ลากลายฟ้าแยกชั้นให้ครบสี่เส้นโดยดูทั้งด้านข้างและมุมเฉียง ทำแผนที่ UV ให้แถบไม่บิดตอนเลี้ยว
- **เตรียมขยับ** ว่ายเดินทางต่อเนื่อง ทำคลิปเลี้ยวเป็นฝูงด้วยแนวลำตัวโค้งและครีบอกช่วยทรงตัว
- **ตรวจภาพ** ถ่ายฝูงจากด้านข้างตอนเลี้ยว เส้นสีฟ้าต้องไม่ไหลไปรวมเป็นปื้นเมื่อเปลี่ยน LOD [Fishes of Australia](https://fishesofaustralia.net.au/home/species/559)

### 07 · ปลาไหลมอเรย์ยักษ์ — Gymnothorax javanicus

```text
Adult Gymnothorax javanicus, giant moray. Long muscular eel with a thick
anterior trunk, blunt substantial head, compact eyes, short tubular nostrils
and a small round gill opening behind each side of the head. Smooth brown
skin with irregular dark leopard-like mottling, including a dark gill-area
patch. Dorsal and anal fin folds meet around the tail. Paired fins are absent.
Show a separate reference with a modest breathing gape and realistic teeth.
No spikes, arm-like fins or monster facial features.
```

- **ขึ้นทรง** สร้างลำตัวเป็นช่วงแล้วลดหน้าตัดจากท้ายหัวไปถึงหาง เชื่อมขอบครีบเข้ากับทรงท้ายโดยให้พับได้ ทำรูเหงือกเล็กด้านข้างและเก็บลายสีน้ำตาลแบบไม่สมมาตร
- **เตรียมขยับ** ให้แกนลำตัวโค้งต่อเนื่องหลายช่วง ทำท่าโผล่หัวจากโพรง อ้าเบา ๆ เพื่อหายใจ พุ่งงับสั้น และถอยกลับ ทำตัวอย่างงับจากมุมข้างโพรงเพื่อเช็กระยะ
- **ตรวจภาพ** โค้งลำตัวเป็นตัว S แล้วครีบ หาง และลายผิวต้องติดกับลำตัว ทดสอบวางในโพรงจริงเพื่อดูขอบ collider กับตำแหน่งหัว [Fishes of Australia](https://fishesofaustralia.net.au/home/species/2041)

### 08 · ฉลามครีบดำ — Carcharhinus melanopterus

```text
Adult Carcharhinus melanopterus, blacktip reef shark. Compact streamlined
reef shark with a short bluntly rounded snout, small eyes, five gill slits
on each side, low ventral mouth and swept pectoral fins. Bronze-gray dorsal
surface, pale belly, light flank band. Distinct black cap with a pale edge
on the first dorsal and clear dark tip on the lower caudal lobe. Vertical
heterocercal tail with a longer upper lobe. Keep denticle texture subtle,
fin margins thin and the closed-mouth profile natural.
```

- **ขึ้นทรง** ใช้มุมบนกำหนดความกว้างของหัวกับครีบอก ตรวจตำแหน่งครีบเล็กจากภาพชนิดจริง ทำร่องเหงือกห้าร่องต่อข้างให้ชัดในโมเดลระยะใกล้
- **เตรียมขยับ** ทำคลิปลาดตระเวนที่หางกวาดซ้ายขวา ลำตัวด้านหน้านิ่งกว่า และเอียงตัวเพื่อเลี้ยว หากใช้ท่างับ ให้ทดสอบอ้าปากจากมุมต่ำและกล้องผู้เล่น
- **ตรวจภาพ** silhouette ในฉากขอบแนวปะการังต้องเห็นครีบหลังปลายดำและหางบนยาว ใช้รูปจริงคุมความกว้างของหัว [Shark Research Institute](https://www.sharks.org/blacktip-reef-shark-carcharhinus-melanopterus)

### 09 · ฉลามวาฬ — Rhincodon typus

```text
Adult Rhincodon typus, whale shark. Massive tapered shark with a very broad
flattened head, small lateral eyes, wide transverse mouth at the front of
the head, five gill slits per side, strong pectoral fins and prominent
longitudinal ridges on the trunk. Slate-blue dorsal skin with well-defined
pale spots and short pale bars in the authentic whale-shark pattern. Pale
underside and tall vertical tail. Keep the pattern readable across the
rounded back and the mouth opening suitable for filter feeding.
```

- **ขึ้นทรง** ใช้มุมหน้ากับด้านบนล็อกหัวแบนกว้าง ทำสันนูนยาวให้มองเห็นด้วยแสงเฉียง วางตารางลายจุดและขีดบนลำตัวให้ไหลไปตามสัน สร้างลายเฉพาะตัวจากภาพอ้างอิง
- **เตรียมขยับ** ท่าว่ายเรียบช้าแต่ยังเห็นน้ำหนักที่หาง ทำท่ากรองอาหารโดยอ้าปากกว้างช้า ๆ แล้วคืนรูปเดิม
- **ตรวจภาพ** มุมหน้าต้องเห็นปากอยู่ที่ขอบหน้าหัว จากมุมด้านบนจุดและสันยังเห็นชัดที่ระยะของเหตุการณ์น้ำเปิด [Florida Museum](https://www.floridamuseum.ufl.edu/discover-fish/species-profiles/whale-shark/)

### 10 · กระเบนราหูมหาสมุทร — Mobula birostris

```text
Adult Mobula birostris, giant oceanic manta ray, typical black-and-white
color morph. Wide diamond-shaped disc, triangular pectoral wings with
tapered tips, paired forward cephalic lobes framing a terminal mouth and
eyes on the outer sides of the head. Small dorsal fin near the tail base
and a long slender tail. Dark back with angular pale shoulder patches that
leave a dark T-shaped region. Light belly with dark markings based on one
reference individual and ventral gill slits. Show a separate underside view.
```

- **ขึ้นทรง** ใช้ภาพด้านบนกำหนดแผ่นครีบและภาพด้านหน้ากำหนดความหนาตรงกลาง ทำครีบส่วนหัวยื่นหน้าแยกซ้ายขวา ทาสีด้านบนและท้องตามภาพอ้างอิงตัวเดียวกัน
- **เตรียมขยับ** ให้ครีบอกโค้งไล่จากโคนถึงปลายและบิดได้ ทำคลิปร่อน ตีกระแสน้ำ เอียงเลี้ยว และผ่อนความเร็วใกล้จุดทำความสะอาด
- **ตรวจภาพ** ตรวจร่องเหงือกจากมุมใต้และแนวพับครีบจากมุมหน้า ขณะตีกระแสน้ำปลายครีบยังมีรูปทรงและไม่หักเป็นข้อ [NOAA Fisheries](https://cd2-www.fisheries.noaa.gov/s3/2025-09/giant-manta-ray-and-devil-ray-aerial-survey-id-guide.pdf)

### 11 · วาฬโอมูระ — Balaenoptera omurai

```text
Adult Balaenoptera omurai, Omura's whale. Slender rorqual shape, elongated
flattened rostrum with a subtle central ridge, low throat pleats, relatively
small tapered pectoral flippers and a small swept dorsal fin far back. Broad
horizontal tail flukes with a central notch and blowholes on top of the head.
Anatomically RIGHT lower jaw is pale cream-white and LEFT lower jaw is dark
gray. Maintain this individual asymmetry in textures across every angle.
Use subdued gray skin with natural tonal variation. Render both lateral
views independently with the animal's anatomical sides spelled out in the brief.
```

- **ขึ้นทรง** วางตำแหน่งครีบหลังค่อนไปท้าย มีร่องใต้คางจากภาพจริง ทำ UV หัวด้านซ้ายและขวาเป็นคนละพื้นที่เพื่อทาสีขากรรไกรถูกฝั่ง
- **เตรียมขยับ** ทำคลิปว่ายโดยโคนหางส่งแรงขึ้นลง ครีบอกช่วยเลี้ยว มีท่าไต่สู่ผิวน้ำให้รูหายใจแตะผิวน้ำก่อนลงใต้น้ำอีกครั้ง
- **ตรวจภาพ** ให้คนรีวิวชี้ซ้ายขวาตามตัววาฬจากมุมบนแล้วตรวจซ้ำกับมุมด้านข้าง ขากรรไกรขวาสว่าง ซ้ายเข้ม หางวางแนวนอน [งานภาคสนามและภาพจำแนกวาฬโอมูระ](https://www.frontiersin.org/journals/marine-science/articles/10.3389/fmars.2019.00067/full)

## 3. ทำให้โมเดลใช้ใน Unity ได้

| ขั้น | เกณฑ์ส่งต่อ |
| --- | --- |
| ขึ้น mesh | เก็บความหนาของหัว ความลาดลำตัว และทรงครีบก่อนทำผิว ใส่แนว polygon รอบปาก โคนครีบ และโคนหางให้พอสำหรับงอ เช็ก normal ด้านครีบบางและทดสอบจากสองด้าน |
| ลงสี | ส่ง Base Color สีจริงภายใต้ไฟขาวโดยไม่อบเงาหรือสีน้ำลงไป ส่ง roughness และ normal แยกไว้สำหรับวัสดุที่รองรับ ทำครีบให้อ่านรูปทรงก่อนเพิ่มความโปร่งใส |
| ทำ rig | ใช้ชื่อสื่อความหมาย เช่น `Root`, `Head`, `Jaw`, `Spine_01`, `Tail_01`, `Pectoral_L` และ `Pectoral_R` ปลาที่งับส่ง marker `Mouth` ให้คนทำเกมเพลย์ |
| ลองขยับ | ส่งคลิป `Swim_Loop` และคลิปพฤติกรรมหลักตามชนิด ลองเลี้ยวสุด หางงอสุด และปากอ้าสุดจากหลายมุม ตรวจรอยแตก ผิวยุบ ฟันทะลุ และครีบทะลุตัว |
| ลดรายละเอียด | เก็บโครงเงาของปาก ครีบและหางใน LOD ที่ไกลขึ้น ตัดรายละเอียดเกล็ดกับเส้นครีบก่อน เป้าตั้งต้นสำหรับ LOD0 ของปลาฝูง 2.5–5k triangles ตัวเล่นได้ 10–18k และตัวใหญ่ 18–32k ปรับตามจำนวนตัวและผล profiler ในฉาก |
| ส่งชุดทดลอง | เก็บสเกลเป็นเมตรและสัดส่วนตัวเต็มวัยตามต้นแบบ ส่ง `.blend`, `.fbx`, textures, ภาพด้านข้างกับหลังเฉียง และคลิปสั้น ระบุชื่อวิทยาศาสตร์กับความยาวตัวที่เลือกในงาน |
| นำเข้า Unity | ตรวจ FBX ว่าหัวชี้ local +Z ด้านบน +Y และความยาวตรงกับ Blender ตั้ง pivot กลางลำตัวและลองหมุนกับกล้องจริง เช็กวัสดุที่ใช้ก่อนต่อ texture maps และทดสอบแยกด้วยไฟขาวกับน้ำใน Nursery |

ตั้งชื่อส่งงานด้วยรหัสชนิดคงที่ เช่น `amphiprion_ocellaris.blend`, `amphiprion_ocellaris.fbx` และ `amphiprion_ocellaris_BaseColor.png` ให้คนทำ gameplay จับคู่ไฟล์ได้ตรงตัว ใช้ collider ที่ทีมเกมวางตามส่วนหัวและลำตัวเพื่อทดสอบระยะกัดและการชนฉาก [Blender FBX](https://docs.blender.org/manual/en/latest/addons/import_export/scene_fbx.html) · [Unity Model Importer](https://docs.unity3d.com/6000.0/Documentation/Manual/class-FBXImporter.html)

สำหรับโปรเจกต์นี้ `Lagoon.shader` ใช้ vertex colors และมีการขยับผิวผ่าน shader ให้พรีวิว texture maps และ rig ด้วยวัสดุทดสอบใน Unity ก่อน แล้วประสานคนทำ shader เมื่อต้องนำวัสดุของโมเดลจริงมาใช้ร่วมกับแสงใต้น้ำ

ก่อนส่ง ให้แนบภาพเทียบจากกล้องเล่นจริงสองระยะ ภาพท่ากลางที่เห็นครบทั้งตัว และคลิปท่าหลักหนึ่งคลิป คนรีวิวควรระบุชนิดได้จากทรงกับลาย ตรวจแนวครีบและปากได้เมื่อหยุดภาพ และนำ FBX เข้าโปรเจกต์ทดลองด้วยสเกลตรงกับที่ส่งไว้

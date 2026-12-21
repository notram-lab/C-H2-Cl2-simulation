# proj8 – 3D Részecske Szimuláció (Több fájlos projekt)

## A projekt felépítése

```
proj8/
├── CMakeLists.txt
└── src/
    ├── main.cpp       ← OpenGL + rajzolás
    ├── particle.h     ← struktúra + class deklaráció
    └── particle.cpp   ← fizika implementáció
```

Ez az első **több fájlos projekt** – a fizika és a vizualizáció szét van választva.

---

## Separation of Concerns

```
particle.h / particle.cpp    main.cpp
─────────────────────────    ────────────────────
Fizika                       Vizualizáció
- pozíció frissítése         - OpenGL rajzolás
- élettartam kezelése        - shader kezelés
- részecskék tárolása        - kamera + perspektíva
```

Ez a **separation of concerns** elve – minden rész csak a saját dolgával foglalkozik.

---

## A particle struktúra

```cpp
struct particle 
{
    float x, y, z;     // 3D pozíció
    float vx, vy, vz;  // 3D sebesség
    float elet;         // élettartam (csökken idővel)
};
```

---

## A particleSystem class

```cpp
class particleSystem {
private:
    std::vector<particle> reszecskek;  // private - kívülről nem módosítható

public:
    void hozzaad(float x, float y, float z, float vx, float vy, float vz);
    void frissit(float dt);
    void kiir();
    int elokSzama();
    const std::vector<particle>& getReszecskek() const;  // getter
};
```

### Miért getter és nem public vector?

```cpp
// ❌ Nem szép - bárki módosíthatja
public:
    std::vector<particle> reszecskek;

// ✅ Szép - csak olvasható kívülről
private:
    std::vector<particle> reszecskek;
public:
    const std::vector<particle>& getReszecskek() const;
```

---

## A fizika – frissit()

```cpp
void particleSystem::frissit(float dt) {
    for (particle& p : reszecskek) {
        p.x += p.vx * dt;   // pozíció frissítése
        p.y += p.vy * dt;
        p.z += p.vz * dt;
        p.elet -= dt;        // öregszik
    }
}
```

**Numerikus integráció:**

```
pozíció += sebesség × deltaTime
```

---

## CMakeLists.txt – több fájlos projekt

```cmake
# ← mindkét .cpp fájlt meg kell adni!
add_executable(proj8 src/main.cpp src/particle.cpp)
```

A `.h` fájlt nem kell felsorolni – a CMake automatikusan megtalálja.

---

## A vertex shader – fragAlpha átadása

```glsl
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float alpha;
out float fragAlpha;      // ← átmegy a fragment shaderbe
void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    fragAlpha = alpha;    // ← itt kell beállítani!
}
```

```glsl
#version 330 core
in float fragAlpha;       // ← megérkezik a vertex shaderből
out vec4 FragColor;
uniform vec3 color;
void main()
{
    FragColor = vec4(color, fragAlpha);
}
```

---

## Véletlenszerű spawn

```cpp
int system_size = 20;
for (int i = 0; i < system_size; i++) {
    ps.hozzaad(
        randomFloat(-1.0f, 1.0f),  // x
        randomFloat(-1.0f, 1.0f),  // y
        randomFloat(-1.0f, 1.0f),  // z
        randomFloat(-0.5f, 0.5f),  // vx
        randomFloat(-0.5f, 0.5f),  // vy
        randomFloat(-0.5f, 0.5f)   // vz
    );
}
```

---

## A rajzolás – minden részecskéhez saját model mátrix

```cpp
glBindVertexArray(sphereVAO);
for (const auto& p : ps.getReszecskek()) {
    if (p.elet <= 0) continue;  // halott részecskét skip

    float alpha = 1.0f;  // nincs halványulás

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(p.x, p.y, p.z));  // pozíció

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(colorLoc, 0.3f, 0.7f, 1.0f);
    glUniform1f(alphaLoc, alpha);

    glDrawArrays(GL_TRIANGLES, 0, sphereVertices.size() / 3);
}
```

---

## Gömb felbontás választása

| stacks/slices | Háromszög/gömb | Minőség         |
| ------------- | ----------------- | ----------------- |
| 3, 3          | 18                | Nagyon szögletes |
| 8, 8          | 128               | Közepes          |
| 16, 16        | 512               | Elég sima ✅     |
| 32, 32        | 2048              | Nagyon sima       |

20 részecske × 512 háromszög = 10,240 háromszög/képkocka – modern gépen semmi.

---

## Amit később hozzá lehet adni

```
🌊 Gravitáció      → vy -= 9.8f * dt
🎨 Halványulás     → alpha = p.elet / p.maxelet
🖱️ Egér spawn      → kattintásra új részecskék
🔄 Respawn         → ha meghal, újraszülessen
🎨 Véletlenszín    → r, g, b a struktúrában
beszorítás egy adott térbe --> 1 x 1 x1 es kockába pl
ütközésre színváltozás -->fokozatosan vörösödik
visszapattanás a falrol
mozgás wasd stb...
```

# proj8 Fejlesztések – Fizikai Szimuláció

## 1. Korlátolt tér – falakról visszapattanás

A részecskék egy -1.0 és +1.0 közötti dobozban mozognak.
Ha elérik a falat, a sebességük megfordul és visszatolódnak a falra.

```cpp
// frissit()-ben minden részecskénél:
if (p.x > 1.0f)  { p.x = 1.0f;  p.vx = -p.vx; }
if (p.x < -1.0f) { p.x = -1.0f; p.vx = -p.vx; }
if (p.y > 1.0f)  { p.y = 1.0f;  p.vy = -p.vy; }
if (p.y < -1.0f) { p.y = -1.0f; p.vy = -p.vy; }
if (p.z > 1.0f)  { p.z = 1.0f;  p.vz = -p.vz; }
if (p.z < -1.0f) { p.z = -1.0f; p.vz = -p.vz; }
```

**Miért kell a pozíció visszatolás (`p.x = 1.0f`)?**
Nélküle a részecske "beragadhat" a falba ha a deltaTime nagy.

---

## 2. Részecske-részecske ütközés

### Az algoritmus

```cpp
for (int i = 0; i < reszecskek.size(); i++) {
    for (int j = i+1; j < reszecskek.size(); j++) {
        // j = i+1 mert:
        // - magával nem hasonlítjuk (i != i)
        // - minden párt csak egyszer vizsgálunk (0-1 ≠ 1-0)
    }
}
```

### Távolság kiszámítása

```cpp
glm::vec3 pos1 = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z};
glm::vec3 pos2 = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z};
float dist = glm::length(pos1 - pos2);
// Pitagorasz 3D-ben: √((x2-x1)² + (y2-y1)² + (z2-z1)²)
```

### Ütközés feltétele

```cpp
if (dist < 0.16f)  // gömb átmérő = 2 × sugár = 2 × 0.08f
```

---

## 3. Fizikailag helyes ütközés

### Normálvektor

```cpp
glm::vec3 normal = glm::normalize(pos2 - pos1);
// Az i részecskétől a j felé mutató egységvektor
```

### Sebesség komponens az ütközés irányában

```cpp
float v1n = glm::dot(vel1, normal);  // i sebessége az ütközés irányában
float v2n = glm::dot(vel2, normal);  // j sebessége az ütközés irányában
```

A **dot product** megadja mennyire "néz" a sebesség az ütközés irányába.

### Sebesség frissítése (tökéletes ütközés)

```cpp
// i részecske - megkapja j iránykomponensét
reszecskek[i].vx += (v2n - v1n) * normal.x;
reszecskek[i].vy += (v2n - v1n) * normal.y;
reszecskek[i].vz += (v2n - v1n) * normal.z;

// j részecske - megkapja i iránykomponensét
reszecskek[j].vx += (v1n - v2n) * normal.x;
reszecskek[j].vy += (v1n - v2n) * normal.y;
reszecskek[j].vz += (v1n - v2n) * normal.z;
```

---

## 4. Penetráció feloldás

**A probléma:** nagy deltaTime esetén a részecskék mélyen egymásba csúszhatnak mire detektáljuk az ütközést → beragadnak.

**A megoldás:** ütközéskor széttolja a pozíciókat:

```cpp
float overlap = 0.16f - dist;              // mennyit fednek át
glm::vec3 korrekcio = normal * (overlap / 2.0f);  // felezve mindkét félnek

reszecskek[i].x -= korrekcio.x;  // i visszatolva
reszecskek[i].y -= korrekcio.y;
reszecskek[i].z -= korrekcio.z;

reszecskek[j].x += korrekcio.x;  // j előretolva
reszecskek[j].y += korrekcio.y;
reszecskek[j].z += korrekcio.z;
```

### A helyes sorrend ütközéskor:

```
1. Normálvektor kiszámítása
2. Sebesség komponensek kiszámítása
3. Pozíció korrekció (szétválasztás)
4. Ütközésszám növelés
5. Sebesség frissítés
```

---

## 5. Ütközési cooldown

**A probléma:** egy ütközés több képkockán át is detektálható → az ütközésszám túl gyorsan nő.

**A megoldás:** ütközés után 0.5 másodpercig nem számolunk újat.

```cpp
// particle struktúrában:
float utkozesCooldown;  // hátralévő cooldown idő

// frissit()-ben:
p.utkozesCooldown -= dt;
if (p.utkozesCooldown < 0) p.utkozesCooldown = 0.0f;

// utkozes()-ben:
if (reszecskek[i].utkozesCooldown <= 0.0f) {
    reszecskek[i].utkozesSzam++;
    reszecskek[i].utkozesCooldown = 0.5f;  // 0.5 mp cooldown
}
```

---

## 6. Hőmérséklet alapú színezés

Az ütközések száma alapján a részecskék színe változik:

```
0 ütközés  → kék   (hideg)
5 ütközés  → sárga (meleg)
10+ ütközés → piros (forró)
```

### Lineáris interpoláció (lerp)

```cpp
glm::vec3 hideg = {0.0f, 0.3f, 1.0f};  // kék
glm::vec3 meleg = {1.0f, 0.9f, 0.0f};  // sárga
glm::vec3 forro = {1.0f, 0.1f, 0.0f};  // piros

// t = 0.0 → hideg, t = 1.0 → forró
float t = glm::clamp((float)p.utkozesSzam / 10.0f, 0.0f, 1.0f);

glm::vec3 szin;
if (t < 0.5f)
    szin = glm::mix(hideg, meleg, t * 2.0f);         // kék → sárga
else
    szin = glm::mix(meleg, forro, (t - 0.5f) * 2.0f); // sárga → piros

glUniform3f(colorLoc, szin.r, szin.g, szin.b);
```

`glm::mix(a, b, t)` = lineáris interpoláció:

- `t = 0.0` → a színt adja
- `t = 1.0` → b színt adja
- `t = 0.5` → a és b közepe

`glm::clamp(x, min, max)` = x-et a min-max tartományra korlátozza.

---

## Összefoglalás – a teljes fizika pipeline

```
frissit(dt):
    1. pozíció frissítés (x += vx * dt)
    2. élettartam csökkentés
    3. cooldown csökkentés
    4. fal ütközés + visszapattanás
    5. utkozes() meghívása

utkozes():
    1. minden pár vizsgálata (i, j = i+1)
    2. távolság kiszámítása
    3. ha dist < átmérő:
        a. normálvektor
        b. sebesség komponensek (dot product)
        c. pozíció korrekció (penetráció feloldás)
        d. ütközésszám + cooldown
        e. sebesség frissítés
```

# Doboz Kirajzolása – GL_LINES + EBO

## Az ötlet

A doboz 8 sarokpontból és 12 élből áll.
OpenGL-ben vonalakat a `GL_LINES` primitívvel rajzolunk.

```
    7─────6
   /|    /|
  4─────5 |
  | 3───|─2
  |/    |/
  0─────1
```

---

## A 8 sarokpont

```cpp
float boxVertices[] = {
    -1.0f, -1.0f, -1.0f,  // 0 - bal alsó hátsó
     1.0f, -1.0f, -1.0f,  // 1 - jobb alsó hátsó
    -1.0f,  1.0f, -1.0f,  // 2 - bal felső hátsó
     1.0f,  1.0f, -1.0f,  // 3 - jobb felső hátsó
    -1.0f, -1.0f,  1.0f,  // 4 - bal alsó elöl
     1.0f, -1.0f,  1.0f,  // 5 - jobb alsó elöl
    -1.0f,  1.0f,  1.0f,  // 6 - bal felső elöl
     1.0f,  1.0f,  1.0f   // 7 - jobb felső elöl
};
```

---

## A 12 él (EBO indexek)

```cpp
unsigned int boxIndices[] = {
    // hátsó lap 4 éle
    0, 1,
    0, 2,
    1, 3,
    2, 3,
    // elülső lap 4 éle
    4, 5,
    4, 6,
    5, 7,
    6, 7,
    // összekötő 4 él
    0, 4,
    1, 5,
    2, 6,
    3, 7
};
```

`GL_LINES` esetén minden **két index** egy vonalat rajzol:

- `0, 1` → 0-s és 1-es pont között vonal
- `0, 2` → 0-s és 2-es pont között vonal
- stb.

---

## VAO + VBO + EBO setup

```cpp
unsigned int boxVAO, boxVBO, boxEBO;
glGenVertexArrays(1, &boxVAO);
glGenBuffers(1, &boxVBO);
glGenBuffers(1, &boxEBO);

glBindVertexArray(boxVAO);

// VBO - a pontok koordinátái
glBindBuffer(GL_ARRAY_BUFFER, boxVBO);
glBufferData(GL_ARRAY_BUFFER, sizeof(boxVertices), boxVertices, GL_STATIC_DRAW);

// EBO - melyik pontok között húzunk vonalat
glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxEBO);
glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(boxIndices), boxIndices, GL_STATIC_DRAW);

glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
glEnableVertexAttribArray(0);
```

---

## Rajzolás a loop-ban

```cpp
glm::mat4 boxModel = glm::mat4(1.0f);  // identitás - nem mozog
glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(boxModel));
glUniform3f(colorLoc, 0.5f, 0.5f, 0.5f);  // szürke szín
glUniform1f(alphaLoc, 1.0f);
glBindVertexArray(boxVAO);
glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);
//              ↑         ↑
//           vonal     24 index (12 él × 2 pont)
```

---

## GL_LINES vs GL_TRIANGLES

|               | GL_TRIANGLES   | GL_LINES                 |
| ------------- | -------------- | ------------------------ |
| Primitív     | Háromszög    | Vonal                    |
| Pontok száma | 3 / primitív  | 2 / primitív            |
| Használat    | Teli alakzatok | Körvonalak, rácsok     |
| Rajzolás     | glDrawArrays   | glDrawElements (EBO-val) |

---

## Miért kell EBO a vonalakhoz?

Az EBO (**Element Buffer Object**) megadja **melyik pontokat** kössük össze.
Nélküle minden egymás utáni pontpárt összekötne – de mi csak a 12 meghatározott élt akarjuk.

```
EBO nélkül:  0-1, 2-3, 4-5, 6-7  (első-második, harmadik-negyedik...)
EBO-val:     pontosan a megadott élek
```

---

## A doboz és a részecske rendszer kapcsolata

A doboz határai (`-1.0f` és `+1.0f`) **pontosan megegyeznek** a fizikai szimulációban lévő falak határaival:

```cpp
// particle.cpp - falak
if (p.x > 1.0f)  { p.x = 1.0f;  p.vx = -p.vx; }  // ← ugyanaz mint a doboz széle
if (p.x < -1.0f) { p.x = -1.0f; p.vx = -p.vx; }

// main.cpp - doboz sarokpontjai
-1.0f ... 1.0f  // ← ugyanaz!
```

Tehát a doboz pontosan azt a teret mutatja ahol a részecskék mozognak. ✅

# Gázszimuláció – Maxwell-Boltzmann eloszlás

## A kinetikus gázelmélet alapja

A gázmolekulák mozgását a **kinetikus gázelmélet** írja le:

```
½mv² = (3/2)kT

ahol:
m = molekula tömege
v = sebesség
k = Boltzmann állandó
T = hőmérséklet
```

**Jelentése:** a hőmérséklet = a molekulák átlagos mozgási energiája.
Magasabb hőmérséklet → gyorsabb molekulák.

---

## Normált egységek

A valódi fizikai konstansok nagyon kicsik:

```
k = 1.38 × 10⁻²³ J/K
m = 3.34 × 10⁻²⁷ kg  (hidrogén)
T = 300 K
→ v ≈ 1579 m/s
```

A szimulációban **normált egységeket** használunk:

```cpp
k = 1.0f   // egyszerűsített
m = 1.0f   // relatív tömeg
T = 1.0f   // relatív hőmérséklet
```

Az arányok megmaradnak – a fizikai viselkedés ugyanaz, csak más a skála.
Olyan mint egy térkép: 1 cm = 1 km, az arányok stimmelnek.

---

## Maxwell-Boltzmann sebesség eloszlás

A valóságban a molekulák **nem egyforma sebességgel** mozognak:

```
Lassú molekulák:   kevés
Közepes sebesség:  legtöbb  ← átlag
Gyors molekulák:   kevés
```

A sebesség kiszámítása:

```cpp
float maxwellSebesseg(float T, float m) {
    float k = 1.0f;
    float r = randomFloat(0.001f, 1.0f);  // 0 elkerülése!
    return sqrt(-2.0f * k * T / m * log(r));
}
```

A `log(r)` mindig negatív (r < 1), ezért a `-2.0f` teszi pozitívvá.

---

## Véletlen irány – gömbi koordináták

A Maxwell sebesség csak egy **nagyságot** ad.
Az irányt véletlenszerűen választjuk – gömbi koordinátákkal:

```cpp
float theta = randomFloat(0.0f, 2.0f * M_PI);  // vízszintes szög
float phi   = randomFloat(0.0f, M_PI);          // függőleges szög

uj.vx = v * sin(phi) * cos(theta);
uj.vy = v * sin(phi) * sin(theta);  // ← sin(theta)!
uj.vz = v * cos(phi);
```

Ez ugyanaz a képlet mint a gömb generálásnál! Az egységgömb egy pontját adja meg véletlenszerűen.

---

## Rugalmas ütközés gázban

Valódi gázmolekuláknál az ütközés **tökéletesen rugalmas** – energia nem vész el:

```cpp
uj.e = 1.0f;  // rugalmas ütközés
```

Az energiamegmaradás miatt:

```
e = 1.0  → (1+1)/2 = 1.0  → teljes sebességcsere
e = 0.7  → (1+0.7)/2 = 0.85 → 85% energia megmarad
e = 0.0  → (1+0)/2 = 0.5  → összetapadnak
```

---

## Hőmérséklet hatása

```cpp
float T = 1.0f;    // hideg → lassú molekulák
float T = 10.0f;   // közepes sebesség
float T = 300.0f;  // meleg → nagyon gyors molekulák
```

Magasabb T → nagyobb átlagsebesség → több ütközés → részecskék gyorsabban pirosulnak.

---

## YAGNI elv – clean code

A `hozzaad()` függvényből kivettük a `vx, vy, vz` paramétereket mert a Maxwell eloszlás felülírja őket.

**YAGNI = "You Aren't Gonna Need It"**
Ne írj kódot amit esetleg majd egyszer talán használsz.

```cpp
// ❌ Volt: felesleges paraméterek
void hozzaad(float x, float y, float z, float vx, float vy, float vz);

// ✅ Most: csak ami kell
void hozzaad(float x, float y, float z);
```

---

## A teljes spawn folyamat

```cpp
void particleSystem::hozzaad(float x, float y, float z) {
    particle uj;
  
    // pozíció
    uj.x = x; uj.y = y; uj.z = z;
  
    // fizikai tulajdonságok
    uj.m = 1.0f;   // tömeg
    uj.e = 1.0f;   // rugalmas ütközés
  
    // Maxwell-Boltzmann sebesség
    float T = 1.0f;
    float v = maxwellSebesseg(T, uj.m);
  
    // véletlenszerű irány gömbi koordinátákkal
    float theta = randomFloat(0.0f, 2.0f * M_PI);
    float phi   = randomFloat(0.0f, M_PI);
    uj.vx = v * sin(phi) * cos(theta);
    uj.vy = v * sin(phi) * sin(theta);
    uj.vz = v * cos(phi);
  
    // élettartam + ütközés adatok
    uj.elet = 30.0f;
    uj.utkozesSzam = 0;
    uj.utkozesCooldown = 0.0f;
  
    reszecskek.push_back(uj);
}
```

---

## Összefoglalás

```
Maxwell-Boltzmann → véletlenszerű sebesség (de nem egyenletes!)
Gömbi koordináták → véletlenszerű irány
e = 1.0           → rugalmas ütközés (energia megmarad)
Normált egységek  → egyszerűbb számítás, same fizika
YAGNI             → csak a szükséges kód
```

# Kémiai Reakció Szimuláció – H + Cl → HCl

## Az ötlet

Fizikailag helyes kémiai reakció szimulációja:

- **H atom** (tipus=0) + **Cl atom** (tipus=1) → **HCl molekula** (tipus=2)
- Csak elegendő energia (ütközésszám) után reagálnak
- Rugós kötés tartja össze a keletkező molekulát

---

## Adatvezérelt megközelítés

Ahelyett hogy kétféle particleSystem-et csináltunk volna, **ugyanaz a kód** kezeli mindkét típust – csak az adatok különböznek:

```cpp
// H atom
ps.hozzaad(x, y, z, 1.0f, 0.08f, 0);   // tömeg=1, sugár=0.08, tipus=0

// Cl atom
ps.hozzaad(x, y, z, 35.0f, 0.14f, 1);  // tömeg=35, sugár=0.14, tipus=1
```

Ez az **adatvezérelt programozás** elve – ugyanaz a logika, különböző adatokkal.

---

## Aktiválási energia – utkozesSzam alapú

A valóságban a molekuláknak elég energiával kell rendelkezniük a reakcióhoz.
A szimulációban az `utkozesSzam` jelzi az energia szintjét:

```cpp
if (reszecskek[i].utkozesSzam >= 10 || reszecskek[j].utkozesSzam >= 10)
{
    reagal(i, j);  // elég energiájuk van → reakció!
}
// különben normál ütközés → szétpattannak
```

**Miért jobb ez mint egy időalapú feltétel?**

- Fizikailag pontosabb – az energia az ütközések számával nő
- Már megvolt az `utkozesSzam` paraméter – minimális változtatás
- A hőmérséklet alapú színezéssel összhangban van (piros = sok ütközés = reakcióképes)

---

## A reagal() függvény – impulzusmegmaradás

```cpp
void particleSystem::reagal(int i, int j)
{
    float m_H   = reszecskek[i].m;
    float m_Cl  = reszecskek[j].m;
    float m_HCl = m_H + m_Cl;  // tömegmegmaradás

    // típus váltás
    reszecskek[i].tipus = 2;  // HCl
    reszecskek[j].tipus = 2;  // HCl

    // közép pozíció
    reszecskek[i].x = (reszecskek[i].x + reszecskek[j].x) / 2.0f;
    reszecskek[i].y = (reszecskek[i].y + reszecskek[j].y) / 2.0f;
    reszecskek[i].z = (reszecskek[i].z + reszecskek[j].z) / 2.0f;

    // impulzusmegmaradás: p = m × v
    // v_HCl = (m_H × v_H + m_Cl × v_Cl) / (m_H + m_Cl)
    reszecskek[i].vx = (m_H * reszecskek[i].vx + m_Cl * reszecskek[j].vx) / m_HCl;
    reszecskek[i].vy = (m_H * reszecskek[i].vy + m_Cl * reszecskek[j].vy) / m_HCl;
    reszecskek[i].vz = (m_H * reszecskek[i].vz + m_Cl * reszecskek[j].vz) / m_HCl;

    // kötés létrehozása
    reszecskek[i].kotesPartner = j;
    reszecskek[j].kotesPartner = i;
}
```

---

## Rugós kötés – Hooke törvény

A kémiai kötés **harmonikus oszcillátorként** viselkedik:

```
F = -k × (dist - r0)

k  = rugóállandó (50.0f)
r0 = egyensúlyi kötéstávolság (0.15f)
```

```cpp
void particleSystem::kotesEro(float dt)
{
    float k  = 50.0f;
    float r0 = 0.15f;

    for (int i = 0; i < reszecskek.size(); i++) {
        if (reszecskek[i].kotesPartner < 0) continue;
        int j = reszecskek[i].kotesPartner;
        if (j <= i) continue;  // ne számoljuk kétszer

        float dist = glm::length(pos2 - pos1);
        float F = k * (dist - r0);  // Hooke törvény

        // v += (F/m) × dt  ← Newton 2. törvénye
        reszecskek[i].vx += F * irany.x / reszecskek[i].m * dt;
        reszecskek[j].vx -= F * irany.x / reszecskek[j].m * dt;
        // ...
    }
}
```

**Miért kell dt?**

```
F = m × a
a = F / m
v += a × dt  ← az idő befolyásolja a sebesség változást
```

---

## kotesPartner – a kötés limitálása

```cpp
int kotesPartner;  // -1 = nincs kötés, ≥0 = partner indexe
```

Ez automatikusan limitálja hogy **csak párok** alakulhassanak ki:

- Egy H csak egy Cl-hez kötődhet
- Egy Cl csak egy H-hoz kötődhet
- HCl + HCl nem reagálnak tovább

Ez fizikailag helyes – a HCl valóban 1:1 arányú kötés!

---

## Kötött részecskék kihagyása az ütközésnél

```cpp
// kötött részecskék nem vesznek részt az ütközés logikában
if (reszecskek[i].kotesPartner >= 0) continue;
if (reszecskek[j].kotesPartner >= 0) continue;
```

Nélküle a kötött párok újra reagálnának – ez hibás viselkedést okozna.

---

## A teljes reakció folyamata

```
1. H és Cl mozognak a dobozban (Maxwell-Boltzmann sebesség)
        ↓
2. Ütközések során utkozesSzam növekszik
        ↓
3. Szín változik: kék → sárga → piros (hőmérséklet)
        ↓
4. Ha utkozesSzam >= 10 ÉS H+Cl találkoznak:
        ↓
5. reagal() → kötés létrehozása + impulzusmegmaradás
        ↓
6. kotesEro() → rugó tartja r0 távolságra (rezgés)
        ↓
7. HCl pár együtt mozog a dobozban
```

---

## Összefoglalás – fizikai elvek a kódban

| Fizikai elv             | Kódban                           |
| ----------------------- | --------------------------------- |
| Tömegmegmaradás       | `m_HCl = m_H + m_Cl`            |
| Impulzusmegmaradás     | `v = (m1*v1 + m2*v2) / (m1+m2)` |
| Aktiválási energia    | `utkozesSzam >= 10`             |
| Harmonikus oszcillátor | `F = k × (dist - r0)`          |
| Newton 2. törvénye    | `v += (F/m) × dt`              |
| Kötési limitálás    | `kotesPartner` (csak 1 partner) |

# Fejlesztési napló – Fizikai és kémiai finomítások

---

## Tömeghelyes rugalmas ütközés

### A probléma

Az eredeti ütközési képlet egyenlő tömegűnek feltételezte az összes részecskét,
ezért H (m=1) és Cl (m=35) ütközésekor a H megállt és a Cl átvette a teljes
sebességét – mint ha egy pingponglabda megállítana egy tekebábut.

### A megoldás – Newton-féle rugalmas ütközés

```cpp
float m1 = reszecskek[i].m;
float m2 = reszecskek[j].m;
float M  = m1 + m2;

float v1_uj = ((m1 - m2) * v1n + 2.0f * m2 * v2n) / M;
float v2_uj = ((m2 - m1) * v2n + 2.0f * m1 * v1n) / M;

glm::vec3 dv1 = (v1_uj - v1n) * normal;
glm::vec3 dv2 = (v2_uj - v2n) * normal;
```

### Fizikai következmény

| Eset           | H sebessége után    | Cl sebessége után   |
| -------------- | --------------------- | --------------------- |
| Régi képlet  | 0 (megáll)           | v (átveszi)          |
| Helyes képlet | -0.94v (visszapattan) | +0.056v (alig mozdul) |

---

## Falütközés – részecske sugár figyelembevétele

### A probléma

Az eredeti kód a részecske **középpontját** ütköztette a fallal, ezért a gömbök
vizuálisan kilógtak a dobozból.

### A megoldás

```cpp
if (p.x > 1.0f - p.sugar) { p.x = 1.0f - p.sugar; p.vx = -p.vx; }
if (p.x < -1.0f + p.sugar) { p.x = -1.0f + p.sugar; p.vx = -p.vx; }
// ugyanígy y és z tengelyekre
```

A részecske középpontja most `sugar` távolságra áll meg a faltól,
tehát a gömb felszíne pontosan érinti a dobozt.

---

## Kötött részecskék falütközése

### A probléma

Ha egy kötött molekula egyik atomja falhoz ért, csak az az atom pattant vissza.
A rugó korrigált, de egy képkockán át a molekula "elnyúlt" a falnál.

### A megoldás – index alapú loop és partner értesítés

```cpp
for (int idx = 0; idx < reszecskek.size(); idx++) {
    particle& p = reszecskek[idx];
    if (p.elet <= 0.0f) continue;

    if (p.x > 1.0f - p.sugar) {
        p.x = 1.0f - p.sugar;
        p.vx = -p.vx;
        if (p.kotesPartner >= 0)
            reszecskek[p.kotesPartner].vx = p.vx;  // partner is fordul
    }
    // ugyanígy y és z tengelyekre
}
```

---

## Halott részecskék kezelése

### A probléma

A részecskék `elet` mezője 0 alá csökkenhet, de a fizika (ütközés, rugóerő,
falpattanás) továbbra is futott rájuk – láthatatlan részecskék ütköztek
a láthatókkal.

### A megoldás

`frissit()`-ben és `utkozes()` minden pass-ában:

```cpp
if (p.elet <= 0.0f) continue;
```

Az `utkozes()`-ban az `i` ellenőrzést a külső loopba, a `j` ellenőrzést
a belső loopba kell helyezni (ne minden j-re ellenőrizze i-t feleslegesen).

---

## Kötött részecske meghal – partner felszabadítása

### A probléma

Ha egy kötött atom élettartama lejárt, partnere még élt, de egy láthatatlan
horgonyhoz volt kötve – a rugóerő egy nem létező atom felé húzta.

### A megoldás – kotesEro()-ban

```cpp
if (reszecskek[i].elet <= 0.0f) {
    reszecskek[j].kotesPartner = -1;
    reszecskek[i].kotesPartner = -1;
    continue;
}
if (reszecskek[j].elet <= 0.0f) {
    reszecskek[i].kotesPartner = -1;
    reszecskek[j].kotesPartner = -1;
    continue;
}
```

---

## NaN védelem a kotesEro()-ban

### A probléma

Ha két kötött atom pontosan ugyanarra a pozícióra kerül (pl. reagal() után),
a `glm::normalize(pos2 - pos1)` 0/0 osztást végez → NaN szennyezi az összes
sebesség értéket.

### A megoldás

```cpp
float dist = glm::length(pos2 - pos1);
if (dist < 0.0001f) continue;  // NaN védelem
glm::vec3 irany = glm::normalize(pos2 - pos1);
```

---

## reagal() – atomok érintési távolságra helyezése

### A probléma

Az eredeti reagal() mindkét atomot a mértani középpontra tolta,
ahol dist=0 → a NaN guard azonnal kihagyta a rugót → a molekula
két atomja örökre egymáson ült, egyetlen pontként mozgott.

### A megoldás – érintési távolságra helyezés

```cpp
void particleSystem::reagal(int i, int j)
{
    float m1 = reszecskek[i].m;
    float m2 = reszecskek[j].m;
    float M  = m1 + m2;

    // CoM sebesség
    float vx = (m1 * reszecskek[i].vx + m2 * reszecskek[j].vx) / M;
    float vy = (m1 * reszecskek[i].vy + m2 * reszecskek[j].vy) / M;
    float vz = (m1 * reszecskek[i].vz + m2 * reszecskek[j].vz) / M;

    // Normálvektor és középpont
    glm::vec3 pos1 = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z};
    glm::vec3 pos2 = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z};
    glm::vec3 mid  = (pos1 + pos2) * 0.5f;
    float dist     = glm::length(pos2 - pos1);

    glm::vec3 normal = (dist > 0.0001f)
                       ? glm::normalize(pos2 - pos1)
                       : glm::vec3(1.0f, 0.0f, 0.0f);

    // Sugarak összegének távolságára helyezés
    float rSum = reszecskek[i].sugar + reszecskek[j].sugar;
    reszecskek[i].x = mid.x - normal.x * rSum * 0.5f;
    reszecskek[i].y = mid.y - normal.y * rSum * 0.5f;
    reszecskek[i].z = mid.z - normal.z * rSum * 0.5f;
    reszecskek[j].x = mid.x + normal.x * rSum * 0.5f;
    reszecskek[j].y = mid.y + normal.y * rSum * 0.5f;
    reszecskek[j].z = mid.z + normal.z * rSum * 0.5f;

    reszecskek[i].vx = vx; reszecskek[i].vy = vy; reszecskek[i].vz = vz;
    reszecskek[j].vx = vx; reszecskek[j].vy = vy; reszecskek[j].vz = vz;

    reszecskek[i].kotesPartner = j;
    reszecskek[j].kotesPartner = i;
}
```

### Miért működik jól

A sugarak összege (`rSum`) mindig nagyobb az egyensúlyi kötéstávolságnál (`r0 = 0.15f`):

| Molekula | rSum | r0   | Rugó kezdeti állapota                                 |
| -------- | ---- | ---- | ------------------------------------------------------- |
| H₂      | 0.16 | 0.15 | Alig nyújtott → gyenge húzás                        |
| HCl      | 0.22 | 0.15 | Nyújtott → erős húzás, majd oszcillál             |
| Cl₂     | 0.28 | 0.15 | Erősen nyújtott → gyors közeledés, majd oszcillál |

A rugó azonnal munkába lép és `r0` körül oszcilláltatja az atomokat –
ez a molekuláris rezgés fizikailag helyes modellje.

---

## Molekula–molekula ütközés (3. pass)

### A probléma

Az ütközési logika 1. pass-a kihagyja a kötött részecskéket, ezért
két molekula (pl. HCl + H₂) átment egymáson mintha a másik nem létezne.

### A megoldás – 3. pass a molekulák tömegközéppontjával

A molekulák tömegközéppontjait ütköztetjük egymással, és a kapott
sebességváltozást mindkét atomra alkalmazzuk:

```cpp
// Molekula tömegközéppont sebesség
glm::vec3 v_i = {
    (reszecskek[i].vx * reszecskek[i].m + reszecskek[pi].vx * reszecskek[pi].m) / M_i,
    ...
};
// Rugalmas ütközés a két molekula között mint merev testek
float v_in_new = ((M_i - M_j) * v_in + 2.0f * M_j * v_jn) / M;
float v_jn_new = ((M_j - M_i) * v_jn + 2.0f * M_i * v_in) / M;
// Mindkét atom kap ugyanakkora dv-t
```

---

## HCl számláló – aktuális és végzett

### Aktuális HCl molekulák száma (dt-nként)

```cpp
int particleSystem::hclJelenleg() const {
    int db = 0;
    for (int i = 0; i < reszecskek.size(); i++) {
        const particle& p = reszecskek[i];
        if (p.elet <= 0.0f) continue;
        if (p.kotesPartner < 0) continue;
        if (p.tipus != 0) continue;  // H oldaláról nézzük → minden pár egyszer
        int partner = p.kotesPartner;
        if (reszecskek[partner].elet <= 0.0f) continue;
        if (reszecskek[partner].tipus == 1) db++;
    }
    return db;
}
```

### HCl párok amik kötött állapotban haltak meg

```cpp
// frissit()-ben, a halál pillanatában:
if (p.elet <= 0.0f) {
    int partner = p.kotesPartner;
    if (partner > idx && reszecskek[partner].elet > 0.0f) {
        bool hcl = (p.tipus == 0 && reszecskek[partner].tipus == 1) ||
                   (p.tipus == 1 && reszecskek[partner].tipus == 0);
        if (hcl) hclVegzett++;
    }
}
```

`idx < kotesPartner` feltétel biztosítja, hogy minden párt csak egyszer
számoljunk – mindig a kisebb indexű atom halálakor.

---

## HUD – Dear ImGui alapú kijelző 

A jobb felső sarokban egy félig átlátszó panel mutatja az aktuális
és végzett HCl molekulák számát.

### Inicializálás (glfwMakeContextCurrent után)

```cpp
IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGui_ImplGlfw_InitForOpenGL(window, true);
ImGui_ImplOpenGL3_Init("#version 330");
ImGui::StyleColorsDark();
```

### Rajzolás (minden képkockán, glClear után)

```cpp
ImGui_ImplOpenGL3_NewFrame();
ImGui_ImplGlfw_NewFrame();
ImGui::NewFrame();

ImGuiIO& io = ImGui::GetIO();
ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 200.0f, 10.0f), ImGuiCond_Always);
ImGui::SetNextWindowSize(ImVec2(190.0f, 80.0f), ImGuiCond_Always);
ImGui::SetNextWindowBgAlpha(0.6f);
ImGui::Begin("##hud", nullptr,
    ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoInputs);
ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "HCl molekulak:");
ImGui::SameLine();
ImGui::Text("%d", ps.hclJelenleg());
ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "HCl vegzett:");
ImGui::SameLine();
ImGui::Text("%d", ps.getHclVegzett());
ImGui::End();

ImGui::Render();
ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
```

### Cleanup (glfwTerminate előtt)

```cpp
ImGui_ImplOpenGL3_Shutdown();
ImGui_ImplGlfw_Shutdown();
ImGui::DestroyContext();
```

---

## Szín és aktiválási energia – vizuális visszajelzés

A részecske színe mutatja az ütközési energiaszintjét:

```cpp
float t = glm::clamp((float)p.utkozesSzam / 20.0f, 0.0f, 1.0f);
glm::vec3 szin = glm::mix(alapSzin * 0.2f, alapSzin, t);
```

| utkozesSzam | H színe            | Reakcióképes?        |
| ----------- | ------------------- | ---------------------- |
| 0–4        | Sötétszürke      | Nem (küszöb: 10)     |
| 5–9        | Közepes szürke    | Nem (bomlásnál igen) |
| 10–19      | Világosabb         | Igen                   |
| 20+         | Teljes fehér/piros | Igen                   |

Ez az Arrhenius-törvényt szemlélteti vizuálisan:
alacsony T → lassú ütközések → sötét részecskék → kevés reakció.

---

## Hőmérséklet hatása a reakcióra

| T érték | Sebesség | HCl kitermelés | Jellemző                |
| --------- | --------- | --------------- | ------------------------ |
| 1         | Lassú    | ~5–10%         | Jól követhető szemmel |
| 50        | Közepes  | ~60–70%        | Egyensúly               |
| 300       | Gyors     | ~90%+           | Szinte teljes konverzió |

T=1 esetén megfigyelhető jelenség: sötétszürke szabad gyökök ütköznek
egymással de szétpattannak, mert `utkozesSzam < 10` →
`elegendoEnergia()` false-t ad vissza → normál rugalmas ütközés történik.

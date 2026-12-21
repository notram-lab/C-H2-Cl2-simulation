#include "particle.h"
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


   
void particleSystem::hozzaad(float x, float y, float z, float tomeg, float sugar, int tipus){
    particle uj;
    uj.x = x;
    uj.y = y;
    uj.z = z;
    uj.elet = 60.0f;
    uj.utkozesSzam = 0;
    uj.utkozesCooldown = 0.0f;
    uj.e = 1.0f;
    uj.m = tomeg;
    uj.sugar = sugar;
    uj.tipus = tipus;
    uj.kotesPartner = -1;

    float T = 300.0f; // szobahőm (normált egységekben)300.0f
    float v = maxwellSebesseg(T, uj.m);

    //véletlen irány
    float theta = randomFloat(0.0f, 2.0f * M_PI);
    float phi = randomFloat(0.0f, M_PI);

    uj.vx = v * sin(phi) * cos(theta);
    uj.vy = v * sin(phi) * sin(theta);
    uj.vz = v * cos(phi);

    reszecskek.push_back(uj);
    

}
 void particleSystem::frissit(float dt) {
    for (particle& p : reszecskek)
    {
        if (p.elet <= 0.0f) continue; 

        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.z += p.vz * dt;
        p.elet -= dt;
        p.utkozesCooldown -= dt;
        if (p.utkozesCooldown < 0) p.utkozesCooldown = 0.0f;

        if ( p.x > 1.0f - p.sugar ) { p.x = 1.0f - p.sugar; p.vx = -p.vx;}
        if (p.x < -1.0f + p.sugar) {p.x = -1.0f + p.sugar; p.vx = -p.vx;}
        if (p.y > 1.0f - p.sugar) { p.y = 1.0f - p.sugar; p.vy = -p.vy;}
        if (p.y < -1.0f + p.sugar) {p.y = -1.0f + p.sugar; p.vy = -p.vy;}
        if (p.z > 1.0f - p.sugar) {p.z = 1.0f - p.sugar; p.vz = -p.vz;}
        if (p.z < -1.0 + p.sugar) {p.z = -1.0f + p.sugar; p.vz = -p.vz;}

        
    }
    utkozes();
    kotesEro(dt);
 }

 void particleSystem::kiir(){
    int sorszam = 1;
    for (particle& p: reszecskek){
        if (p.elet > 0) {
            std::cout << "reszecske: " << sorszam << " ";
            std:: cout << " x= " << p.x << " ";
            std::cout << " y= " <<p.y << " ";
            std::cout << "elet= " << p.elet << " ";

        }
        sorszam ++;
    }
 }

 int particleSystem::elokSzama() {
    int elok = 0;
    for (particle& p:reszecskek){
        elok += (p.elet > 0) ? 1:0;
    }
    return elok;

 }

 //getter fv ami segítségével olvasni tudjuk a részecskék adatait mivel azok enm publikusak
 const std::vector<particle>& particleSystem::getReszecskek() const {
    return reszecskek;
 }

void particleSystem::utkozes()
{
    // ═══════════════════════════════════════════
    // 1. PASS: szabad vs szabad - reakciók + normál ütközés
    // ═══════════════════════════════════════════
    for (int i = 0; i < reszecskek.size(); i++){
       
        if (reszecskek[i].kotesPartner >= 0) continue;  // i szabad legyen

        for (int j = i+1; j < reszecskek.size(); j++){
            //él e?
            if (reszecskek[i].elet <= 0.0f) continue;
            if (reszecskek[j].elet <= 0.0f) continue;
                
            if (reszecskek[j].kotesPartner >= 0) continue;  // j is szabad legyen

            glm::vec3 pos1 = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z};
            glm::vec3 pos2 = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z};
            float dist = glm::length(pos1 - pos2);
            float utkozesiTavolsag = reszecskek[i].sugar + reszecskek[j].sugar;

            if (dist < utkozesiTavolsag ) {
                int tipi = reszecskek[i].tipus;
                int tipj = reszecskek[j].tipus;

                // H + Cl → HCl
                if ((tipi == 0 && tipj == 1) || (tipi == 1 && tipj == 0)) {
                    if (elegendoEnergia(i, j)) {
                        reagal(i, j);
                        continue;
                    }
                }
                // H + H → H₂
                else if (tipi == 0 && tipj == 0) {
                    if (elegendoEnergia(i, j)) {
                        reagal(i, j);
                        continue;
                    }
                }
                // Cl + Cl → Cl₂
                else if (tipi == 1 && tipj == 1) {
                    if (elegendoEnergia(i, j)) {
                        reagal(i, j);
                        continue;
                    }
                }

                // normál ütközés
                glm::vec3 normal = glm::normalize(pos2 - pos1);
                glm::vec3 vel1 = {reszecskek[i].vx, reszecskek[i].vy, reszecskek[i].vz};
                glm::vec3 vel2 = {reszecskek[j].vx, reszecskek[j].vy, reszecskek[j].vz};
                float v1n = glm::dot(vel1, normal);
                float v2n = glm::dot(vel2, normal);

                float overlap = utkozesiTavolsag - dist;
                glm::vec3 korrekcio = normal * (overlap / 2.0f);
                reszecskek[i].x -= korrekcio.x;
                reszecskek[i].y -= korrekcio.y;
                reszecskek[i].z -= korrekcio.z;
                reszecskek[j].x += korrekcio.x;
                reszecskek[j].y += korrekcio.y;
                reszecskek[j].z += korrekcio.z;

                if (reszecskek[i].utkozesCooldown <= 0.0f) {
                    reszecskek[i].utkozesSzam++;
                    reszecskek[i].utkozesCooldown = 0.5f;
                }
                if (reszecskek[j].utkozesCooldown <= 0.0f) {
                    reszecskek[j].utkozesSzam++;
                    reszecskek[j].utkozesCooldown = 0.5f;
                }
                //-----uj logika az ütközéshez

                float m1 = reszecskek[i].m;
                float m2 = reszecskek[j].m;
                float M = m1 + m2;

                float v1_uj = ((m1 - m2) * v1n + 2.0f * m2 * v2n) / M;
                float v2_uj = ((m2- m1) * v2n + 2.0f * m1 * v1n) /M ; 

                //változás alkalmazása normál irányba
                glm::vec3 dv1 = (v1_uj - v1n ) * normal;
                glm::vec3 dv2 = (v2_uj - v2n) * normal;

                reszecskek[i].vx += dv1.x;
                reszecskek[i].vy += dv1.y;
                reszecskek[i].vz += dv1.z;

                reszecskek[j].vx += dv2.x;
                reszecskek[j].vy += dv2.y;
                reszecskek[j].vz += dv2.z;

            }
        }
    }

    // ═══════════════════════════════════════════
    // 2. PASS: szabad vs kötött - bomlik
    // ═══════════════════════════════════════════
    for (int i = 0; i < reszecskek.size(); i++){
        if (reszecskek[i].kotesPartner >= 0) continue;  // i szabad legyen

        for (int j = 0; j < reszecskek.size(); j++){
            //él e?
            if (reszecskek[i].elet <= 0.0f) continue;
            if (reszecskek[j].elet <= 0.0f) continue;

            if (i == j) continue;
            if (reszecskek[j].kotesPartner < 0) continue;  // j kötött legyen


            glm::vec3 pos1 = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z};
            glm::vec3 pos2 = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z};
            float dist = glm::length(pos1 - pos2);
            float utkozesiTavolsag = reszecskek[i].sugar + reszecskek[j].sugar;

            if (dist < utkozesiTavolsag) {
                int k = reszecskek[j].kotesPartner;  // j partnere

                // csak akkor bomlik ha j és k azonos típusú (H₂ vagy Cl₂)
                bool homogeenMolekula = (reszecskek[j].tipus == reszecskek[k].tipus);

                if (homogeenMolekula && 
                    reszecskek[i].utkozesSzam >= 5 && 
                    elegendoEnergia(i, j)) {
                    bomlik(i, j);
                    break;
                }
            }
        }
    }
        // 3. PASS: kötött vs kötött – rugalmas ütközés (molekula–molekula)
    for (int i = 0; i < reszecskek.size(); i++) {
        if (reszecskek[i].kotesPartner < 0) continue;  // i kötött legyen
        if (reszecskek[i].elet <= 0.0f) continue;
        int pi = reszecskek[i].kotesPartner;
        if (pi < i) continue;  // minden molekulapárt csak egyszer

        for (int j = 0; j < reszecskek.size(); j++) {
            if (reszecskek[j].kotesPartner < 0) continue;
            if (reszecskek[j].elet <= 0.0f) continue;
            if (j == i || j == pi) continue;  // ne magával
            int pj = reszecskek[j].kotesPartner;
            if (pj < 0) continue;

            // Molekula tömegközéppontjai
            glm::vec3 cm_i = {
                (reszecskek[i].x + reszecskek[pi].x) * 0.5f,
                (reszecskek[i].y + reszecskek[pi].y) * 0.5f,
                (reszecskek[i].z + reszecskek[pi].z) * 0.5f
            };
            glm::vec3 cm_j = {
                (reszecskek[j].x + reszecskek[pj].x) * 0.5f,
                (reszecskek[j].y + reszecskek[pj].y) * 0.5f,
                (reszecskek[j].z + reszecskek[pj].z) * 0.5f
            };

            float atkozesiR = reszecskek[i].sugar + reszecskek[pi].sugar +
                            reszecskek[j].sugar + reszecskek[pj].sugar;
            float dist = glm::length(cm_j - cm_i);
            if (dist > atkozesiR || dist < 0.0001f) continue;

            float M_i = reszecskek[i].m + reszecskek[pi].m;
            float M_j = reszecskek[j].m + reszecskek[pj].m;
            float M   = M_i + M_j;

            // Molekulák CoM sebességei
            glm::vec3 v_i = {
                (reszecskek[i].vx * reszecskek[i].m + reszecskek[pi].vx * reszecskek[pi].m) / M_i,
                (reszecskek[i].vy * reszecskek[i].m + reszecskek[pi].vy * reszecskek[pi].m) / M_i,
                (reszecskek[i].vz * reszecskek[i].m + reszecskek[pi].vz * reszecskek[pi].m) / M_i
            };
            glm::vec3 v_j = {
                (reszecskek[j].vx * reszecskek[j].m + reszecskek[pj].vx * reszecskek[pj].m) / M_j,
                (reszecskek[j].vy * reszecskek[j].m + reszecskek[pj].vy * reszecskek[pj].m) / M_j,
                (reszecskek[j].vz * reszecskek[j].m + reszecskek[pj].vz * reszecskek[pj].m) / M_j
            };

            glm::vec3 normal = glm::normalize(cm_j - cm_i);
            float v_in = glm::dot(v_i, normal);
            float v_jn = glm::dot(v_j, normal);

            float v_in_new = ((M_i - M_j) * v_in + 2.0f * M_j * v_jn) / M;
            float v_jn_new = ((M_j - M_i) * v_jn + 2.0f * M_i * v_in) / M;

            glm::vec3 dv_i = (v_in_new - v_in) * normal;
            glm::vec3 dv_j = (v_jn_new - v_jn) * normal;

            // Mindkét atomra alkalmazzuk a molekula ΔV-jét
            reszecskek[i].vx  += dv_i.x; reszecskek[i].vy  += dv_i.y; reszecskek[i].vz  += dv_i.z;
            reszecskek[pi].vx += dv_i.x; reszecskek[pi].vy += dv_i.y; reszecskek[pi].vz += dv_i.z;
            reszecskek[j].vx  += dv_j.x; reszecskek[j].vy  += dv_j.y; reszecskek[j].vz  += dv_j.z;
            reszecskek[pj].vx += dv_j.x; reszecskek[pj].vy += dv_j.y; reszecskek[pj].vz += dv_j.z;
        }
    }



}

void particleSystem::reagal(int i, int j)
{
    float m1 = reszecskek[i].m;
    float m2 = reszecskek[j].m;
    float M  = m1 + m2;

    // CoM sebesség – impulzusmegmaradás
    float vx = (m1 * reszecskek[i].vx + m2 * reszecskek[j].vx) / M;
    float vy = (m1 * reszecskek[i].vy + m2 * reszecskek[j].vy) / M;
    float vz = (m1 * reszecskek[i].vz + m2 * reszecskek[j].vz) / M;

    // Normálvektor és mértani középpont
    glm::vec3 pos1   = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z};
    glm::vec3 pos2   = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z};
    glm::vec3 mid    = (pos1 + pos2) * 0.5f;
    float     dist   = glm::length(pos2 - pos1);

    glm::vec3 normal = (dist > 0.0001f)
                       ? glm::normalize(pos2 - pos1)
                       : glm::vec3(1.0f, 0.0f, 0.0f);  // fallback ha pontosan egymáson vannak

    // Sugarak összegének távolságára helyezés a meglévő tengely mentén
    float rSum = (reszecskek[i].sugar + reszecskek[j].sugar);
    reszecskek[i].x = mid.x - normal.x * rSum * 0.5f;
    reszecskek[i].y = mid.y - normal.y * rSum * 0.5f;
    reszecskek[i].z = mid.z - normal.z * rSum * 0.5f;

    reszecskek[j].x = mid.x + normal.x * rSum * 0.5f;
    reszecskek[j].y = mid.y + normal.y * rSum * 0.5f;
    reszecskek[j].z = mid.z + normal.z * rSum * 0.5f;

    // Azonos CoM sebesség
    reszecskek[i].vx = vx; reszecskek[i].vy = vy; reszecskek[i].vz = vz;
    reszecskek[j].vx = vx; reszecskek[j].vy = vy; reszecskek[j].vz = vz;

    reszecskek[i].kotesPartner = j;
    reszecskek[j].kotesPartner = i;
}


float maxwellSebesseg(float T, float m) {
    float k = 1.0f; //normált egységek
    float r = randomFloat(0.001f, 1.0f); // 0 elkerülése
    return sqrt(-2.0f * k * T / m * log(r));
}


void particleSystem::kotesEro(float dt)
{
    float k = 50.0f; //rugóállandó
    float r0 = 0.15f; //egyensulyi kötéstáv

    for (int i = 0; i < reszecskek.size(); i++){
        if (reszecskek[i].kotesPartner < 0) continue; //nincs kötés

        int j = reszecskek[i].kotesPartner;
        if (j <= i) continue; // ne számuljjuk 2x
//---------------------------
        // Ha az egyik meghalt, szabadítsd fel a másikat is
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
//-----------------------------
        glm::vec3 pos1 = {reszecskek[i].x, reszecskek[i].y, reszecskek[i].z}; 
        glm::vec3 pos2 = {reszecskek[j].x, reszecskek[j].y, reszecskek[j].z}; 

        float dist = glm::length(pos2-pos1);
        if (dist < 0.0001f) continue;
        glm::vec3 irany = glm::normalize(pos2-pos1);

        //Hooke törvény
        float F = k * (dist - r0);

        //erő alkalamazása mindkét részecskére
        reszecskek[i].vx += F * irany.x / reszecskek[i].m * dt;
        reszecskek[i].vy += F * irany.y / reszecskek[i].m * dt;
        reszecskek[i].vz += F * irany.z / reszecskek[i].m * dt;

        reszecskek[j].vx -= F * irany.x / reszecskek[j].m * dt;
        reszecskek[j].vy -= F * irany.y / reszecskek[j].m * dt;
        reszecskek[j].vz -= F * irany.z / reszecskek[j].m * dt;

        //kotott részecskék is ütközhetnek
        if (reszecskek[i].utkozesCooldown <=0.0f){
        reszecskek[i].utkozesSzam++;
        reszecskek[i].utkozesCooldown = 0.5f;
        }
        if (reszecskek[j].utkozesCooldown <=0.0f){
        reszecskek[j].utkozesSzam++;
        reszecskek[j].utkozesCooldown = 0.5f;
        }

    }
}

void particleSystem::bomlik(int i, int j)
{
    /*
    1. Gyök (i) nekiütközik molekulának (j és j.kotesPartner)
2. Ha molekula elegendő energiával rendelkezik:
   a. Molekula egyik tagja (j) kötést alkot a gyökkel (i)
   b. Molekula másik tagja (j.kotesPartner) felszabadul → új gyök
   c. Kötések átrendezése
   */

  //k molekula aki felszabadul
    int k = reszecskek[j].kotesPartner;

    //k felszabadul -> új gyök lesz

    reszecskek[k].kotesPartner = -1;

    //i és j új kötést alkot
    reszecskek[j].kotesPartner = i;
    reszecskek[i].kotesPartner = j;


    //i gyök tipusa + jj gyök tiőusa ->eredmény
    int tipi = reszecskek[i].tipus; //gyök
    int tipj = reszecskek[j].tipus; // molekula tagja (0 vagy 1)

    //k kap egy kis lökést az ellentétes irányba

    glm::vec3 irany = glm::normalize(glm::vec3(
        reszecskek[k].x-reszecskek[j].x,
         reszecskek[k].y-reszecskek[j].y,
          reszecskek[k].z-reszecskek[j].z)
    );
    float lokes = 0.5f;
    reszecskek[k].vx +=irany.x * lokes;
    reszecskek[k].vy += irany.y * lokes;
    reszecskek[k].vz += irany.z *lokes;
    

   }
   
bool particleSystem::elegendoEnergia(int i, int j)
{
    return reszecskek[i].utkozesSzam >= 10 || reszecskek[j].utkozesSzam >= 10;
}
   

void particleSystem::hozzaadMolekula(float x, float y, float z, 
                                      float tomeg, float sugar, int tipus)
{
    // két atom egymás mellé spawning
    hozzaad(x - sugar, y, z, tomeg, sugar, tipus);
    hozzaad(x + sugar, y, z, tomeg, sugar, tipus);
    
    // azonnal összeköti őket
    int i = reszecskek.size() - 2;
    int j = reszecskek.size() - 1;
    // ← ugyanolyan sebesség mindkettőnek!
    reszecskek[j].vx = reszecskek[i].vx;
    reszecskek[j].vy = reszecskek[i].vy;
    reszecskek[j].vz = reszecskek[i].vz;

    reszecskek[i].kotesPartner = j;
    reszecskek[j].kotesPartner = i;
}

int particleSystem::HCljelenleg() const 
{
    int db = 0;
    for (int i = 0; i < reszecskek.size(); i++)
    {
        const particle& p = reszecskek[i];
        if (p.elet <= 0.0f) continue;
        if (p.kotesPartner < 0) continue;

        //csak a H oldalrol nézze-> minden pár egyszer
        if (p.tipus != 0) continue;

        int partner = p.kotesPartner;
        if (reszecskek[partner].elet <= 0.0f) continue;
        if (reszecskek[partner].tipus == 1) db++;
    }
    return db;
}
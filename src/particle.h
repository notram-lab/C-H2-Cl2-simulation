#pragma once // megakadályozza a kettős beillesztést, hogya  fordításba csak egyszer kerüljön bele
#include <vector>
#include <cstdlib>
#include <cmath>

inline float randomFloat(float min, float max) {
    return min + (float)rand() / RAND_MAX * (max - min);
}

struct particle 
{
    float x, y, z; // mem kell mögé assignolni semmilyen variable-t emrt ez csak deklaráció, majd használatnál beleteszed
    float vx, vy, vz;
    float elet;
    int utkozesSzam;
    float utkozesCooldown; //hogy ne ragadjanak egybe
    float e; //energia
    float m; //tömeg
    float sugar; //sugár
    int tipus; // 0 = H; 1 = Cl, 2= HCl kotes partner >=0 esetén kötött
    int kotesPartner; //melyik részecskéhez van kötve -1 = nincs kötés
};

class particleSystem {
private:
    std::vector<particle> reszecskek;

public:
    void hozzaad(float x, float y, float z, float tomeg, float sugar, int tipus);
    void frissit(float dt);
    void kiir();
    int elokSzama();
    const std::vector<particle>& getReszecskek() const;
    void utkozes();
    void reagal(int i, int j);
    void kotesEro(float dt);
    bool elegendoEnergia(int i, int j);
    void bomlik(int i, int j);
    void hozzaadMolekula(float x, float y, float z, float tomeg, float sugar, int tipus);
    int HCljelenleg() const;
    
};

float maxwellSebesseg(float T, float m);

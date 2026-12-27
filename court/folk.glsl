// Shared by folk.vert and folk.frag. The matrices are play.frag's: a column a person.
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float court;
    float who;     // which column
    float look;    // which of the four bodies
    float female;
    float rows;    // rings a body; of the model: points in its strip, two and two
    float far_;    // 1: not how they look but how far they are
    float model;   // over 0: not a grid of rings but ui/qml/player.png, and how many rows its points take there
    vec2 size;
    mat4 cam;
    mat4 pA;
    mat4 pB;
    mat4 pC;
    mat4 pD;
    mat4 hA;
    mat4 hB;
    mat4 hC;
    mat4 hD;
    mat4 xA;
    mat4 xB;
    mat4 jPel;
    mat4 jChe;
    mat4 jHea;
    mat4 jHL;
    mat4 jHR;
    mat4 jKL;
    mat4 jKR;
    mat4 jFL;
    mat4 jFR;
    mat4 jSL;
    mat4 jSR;
    mat4 jEL;
    mat4 jER;
    mat4 jAL;
    mat4 jAR;
    mat4 jDL;
    mat4 jDR;
};

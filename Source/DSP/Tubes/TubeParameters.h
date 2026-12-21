#pragma once

namespace Solis::DSP
{
    struct PentodeParams
    {
        const char* name;

        // Parámetros Koren (ecuaciones ip / is)
        double mu;
        double ex;
        double kg1;
        double kg2;
        double kp;
        double kvb;
        double kp2;  // Factor Early (1 + v_pk / kp2) para Ri real de pentodo; <= 0 = Koren puro

        // Parámetros Cohen (corriente de grilla ig, continuidad C1)
        double gridVy;
        double gridKn;
        double gridRgk;

        // Capacitancias parásitas reales de pentodo (Faradios)
        double cIn;  // Entrada (g1 -> g2/g3/k/f/s)
        double cOut; // Salida  (a  -> g2/g3/k/f/s)
        double cga;  // Realimentación Miller real (NO 2.4 pF de triodo)
        double cgf;  // Grilla 1 - filamento

        // Perfil de envejecimiento (0% = NOS fuerte, 25% = Nominal, 100% = Fin de vida)
        double nosPlateScale;
        double nosScreenScale;
        double eolPlateScale;
        double eolScreenScale;

        // Referencias de ruido térmico y hum residual
        double eqNoiseResOhm;
        double humVoltsRms;
        double nominalBPlusVolts;
    };

    // EF804S (Telefunken EF804)
    // Calibración provisional: RMSE 0.1197 mA sobre 33 pts (250 V, -2 V, 140 V nominal)
    // Nom: Ia=2.9994 mA, Ig2=0.6000 mA, S=2.0027 mA/V, Ri=2.0050 MOhm
    // Nota: eqNoiseResOhm y Cohen gridKn/gridRgk son estimaciones provisionales;
    //       gridVy - gridKn = -1.30 V coincide con el umbral Ug1e de la ficha.
    inline constexpr PentodeParams kEF804SParams = {
        "EF804S",
        /*mu=*/   37.839128,
        /*ex=*/    1.242411,
        /*kg1=*/2120.4895,
        /*kg2=*/3320.8202,
        /*kp=*/  221.0266,
        /*kvb=*/   5.0653,
        /*kp2=*/8519.29,

        /*gridVy=*/  -0.80,
        /*gridKn=*/   0.50,
        /*gridRgk=*/1200.0,

        /*cIn=*/ 4.8e-12,
        /*cOut=*/6.0e-12,
        /*cga=*/ 0.002e-12,  // <= 0.002 pF (en el escaneo original Telefunken aparece transpuesto con cg1/f)
        /*cgf=*/ 0.06e-12,

        // En EF804S.pdf no hay tabla EOL; se adopta la misma envolvente suave de degradación que E83F
        /*nosPlateScale=*/  1.13,
        /*nosScreenScale=*/ 1.190476,
        /*eolPlateScale=*/  0.70,
        /*eolScreenScale=*/ 0.595238,

        /*eqNoiseResOhm=*/    1000.0,
        /*humVoltsRms=*/      5.0e-6, // U_Br medio = 5 uV en hoja de datos
        /*nominalBPlusVolts=*/220.0
    };

    // E83F (Philips E83F)
    // Calibración provisional: RMSE 0.4883 mA sobre 24 pts (208.0035 V, -1.9965 V, 118.0035 V nominal)
    // Nom: Ia=9.8634 mA, Ig2=2.1000 mA, S=9.0345 mA/V, Ri=0.5160 MOhm
    // Nota: Cohen gridKn/gridRgk son estimaciones provisionales;
    //       gridVy - gridKn = -0.25 V coincide con el inicio de +Ig1 observado en Clase A.
    inline constexpr PentodeParams kE83FParams = {
        "E83F",
        /*mu=*/   37.822408,
        /*ex=*/    1.297608,
        /*kg1=*/ 401.6875,
        /*kg2=*/ 614.7167,
        /*kp=*/  190.1443,
        /*kvb=*/  10.2615,
        /*kp2=*/24186.05,

        /*gridVy=*/  0.25,
        /*gridKn=*/  0.50,
        /*gridRgk=*/800.0,

        /*cIn=*/ 8.0e-12,    // 8 pF en frío (10.8 pF en caliente)
        /*cOut=*/3.5e-12,
        /*cga=*/ 0.015e-12,  // <= 15 mpF
        /*cgf=*/ 0.15e-12,

        // Relaciones exactas Col I / Col II / Col III de la ficha E83F
        /*nosPlateScale=*/  1.13,          // 11.3 / 10.0 mA
        /*nosScreenScale=*/ 2.5 / 2.1,     // 2.5  / 2.1  mA
        /*eolPlateScale=*/  0.70,          // 7.0  / 10.0 mA
        /*eolScreenScale=*/ 1.25 / 2.1,    // 1.25 / 2.1  mA

        /*eqNoiseResOhm=*/    36000.0, // R_eq AF máx. = 36 kOhm
        /*humVoltsRms=*/      0.5e-3,  // Hum máx. = 0.5 mV RMS
        /*nominalBPlusVolts=*/220.0
    };
}

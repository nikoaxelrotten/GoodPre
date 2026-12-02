#pragma once
#include <cmath>

// Curvas de saturacion de GoodPre (funciones puras, se usan en el procesador sobremuestreado x4).
namespace gp
{
enum Character { Clean = 0, Warm = 1, Iron = 2, NumCharacters };

struct SatState
{
    double dcX = 0.0, dcY = 0.0;   // bloqueador de continua (Warm / Iron)
    double lp = 0.0;               // separador de graves (Iron)
};

// Coeficientes que dependen de la frecuencia de muestreo (la del dominio sobremuestreado)
struct SatCoefs
{
    double lpCoef = 0.01, dcR = 0.9999;
    void set (double fsOs)
    {
        lpCoef = 1.0 - std::exp (-2.0 * 3.14159265358979323846 * 140.0 / fsOs);   // graves por debajo de ~140 Hz
        dcR = 1.0 - 2.0 * 3.14159265358979323846 * 8.0 / fsOs;                     // pasaaltos de ~8 Hz
    }
};

// x ya incluye la ganancia de entrada. drive 0..1. Devuelve la senal saturada (sin mezclar con la seca).
inline double saturate (int character, double x, double drive, SatState& s, const SatCoefs& c)
{
    const double bend = 1.0 + drive * 5.0;
    switch (character)
    {
        default:
        case Clean:   // tanh simetrico: armonicos impares
            return std::tanh (x * bend) / std::tanh (bend);

        case Warm:    // tanh asimetrico: suma armonicos pares (2.o), calido
        {
            const double b = 0.35 * drive;
            const double nrm = std::tanh (bend + b) - std::tanh (b);
            const double y = (std::tanh (x * bend + b) - std::tanh (b)) / nrm;
            const double out = y - s.dcX + c.dcR * s.dcY;
            s.dcX = y; s.dcY = out;
            return out;
        }

        case Iron:    // estilo transformador: los graves saturan antes y mas
        {
            s.lp += c.lpCoef * (x - s.lp);
            const double low = s.lp, high = x - low;
            const double bendLow = 1.0 + drive * 11.0, b = 0.12 * drive;
            const double nrmL = std::tanh (bendLow + b) - std::tanh (b);
            const double yl = (std::tanh (low * bendLow + b) - std::tanh (b)) / nrmL;
            const double yh = std::tanh (high * bend) / std::tanh (bend);
            const double y = yl + yh;
            const double out = y - s.dcX + c.dcR * s.dcY;
            s.dcX = y; s.dcY = out;
            return out;
        }
    }
}
} // namespace gp

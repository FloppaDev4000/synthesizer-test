#include <iostream>
#include <stdio.h>

#include "olcNoiseMaker.h"

using namespace std;

constexpr int screenX = 600;
constexpr int screenY = 500;

atomic<double> dFreqOutput = 0.0;
const double baseVolume = 0.03;
atomic<double> volume = baseVolume;

double dOctaveBase = 110.0;
double d12thRootOf2 = pow(2.0, 1.0 / 12);

struct sEnvelopeADSR
{
    double dAttackTime;
    double dDecayTime;
    double dReleaseTime;

    double dSustainAmp;
    double dStartAmp;

    double dStartTime;
    double dStopTime;

    bool bNoteOn;

    sEnvelopeADSR()
    {
        dAttackTime = 0.01;
        dDecayTime = 0.01;
        dStartAmp = 1.0;
        dSustainAmp = 0.8;
        dReleaseTime = 0.02;

        dStartTime = 0.0;
        dStopTime = 0.0;

        bNoteOn = false;
    }

    double getAmplitude(double dTime)
    {
        double dAmp = 0.0;
        double dLifeTime = dTime - dStartTime;

        if (bNoteOn)
        {
            //---------------------ADS
            // attack
            if (dLifeTime <= dAttackTime)
                dAmp = (dLifeTime / dAttackTime) * dStartAmp;
            // decay
            if (dLifeTime > dAttackTime && dLifeTime <= (dAttackTime + dDecayTime))
                dAmp = ((dLifeTime - dAttackTime) / dDecayTime) * (dSustainAmp - dStartAmp) + dStartAmp;
            // sustain
            if (dLifeTime > (dAttackTime + dDecayTime))
                dAmp = dSustainAmp;
        }
        else
        {
            // R
            dAmp = ((dTime - dStopTime) / dReleaseTime) * (0.0 - dSustainAmp) + dSustainAmp;
        }

        if (dAmp <= 0.0001)
        {
            dAmp = 0;
        }


        return dAmp;
    }

    void noteOn(double dTimeOn)
    {
        dStartTime = dTimeOn;
        bNoteOn = true;
    }

    void noteOff(double dTimeOff)
    {
        dStopTime = dTimeOff;
        bNoteOn = false;
    }
};


sEnvelopeADSR env;

double osc(double, double, int);

double w(double dHertz) { return dHertz * 2 * PI; }

double makeNoise(double dTime)
{
    double sinValue = env.getAmplitude(dTime) * osc(dFreqOutput, dTime, 3);
    return sinValue;
}

double osc(double dHertz, double dTime, int nType)
{
    switch (nType)
    {
    case 0: // sine
        return volume * sin(w(dHertz) * dTime);
    case 1: // square
        return volume * sin(w(dHertz) * dTime) > 0.0 ? 1.0*volume : -1.0*volume;
    case 2: // triangle
        return volume * asin(sin(w(dHertz) * dTime)) * (2/ PI);
    case 3: // saw
        return volume * (2.0 / PI) * (dHertz * PI * fmod(dTime, 1.0 / dHertz) - (PI / 2.0));
    case 4: // noise
        //return volume * ( 2.0 * ((double)rand() / (double)RAND_MAX) - 1.0);
    default:
        return 0.0;
    }

}



int main()
{
    wcout << "synthesizer" << endl;

    vector<wstring> devices = olcNoiseMaker<short>::Enumerate();

    for (auto d : devices) wcout << "Found output device:" << d << endl;
    
    olcNoiseMaker<short> sound(devices[0], 44100, 1, 8, 512);

    // link func w/ noise machine
    sound.SetUserFunction(makeNoise);


    int nCurrentKey = -1;
    bool bKeyPressed = false;
         
    while (1)
    {
        bKeyPressed = false;
        // add keeb input
        for (int k = 0; k < 15; k++)
        {
            if (GetAsyncKeyState((unsigned char)("ZSXCFVGBNJMK\xbcL\xbe"[k])) & 0x8000)
            {
                if (nCurrentKey != k)
                {
                    dFreqOutput = dOctaveBase * pow(d12thRootOf2, k);
                    env.noteOn(sound.GetTime());
                    nCurrentKey = k;

                }
                bKeyPressed = true;
            }
        }

        if (!bKeyPressed)
        {
            if (nCurrentKey != -1)
            {
                env.noteOff(sound.GetTime());
                nCurrentKey = -1;
            }
        }
    }

    float Am = 1;
    float Fr = 0.1;
    float Ph = 0.0;
    float Di = 0;
    float y;

}

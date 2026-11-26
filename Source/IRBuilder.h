#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace IRBuilder
{
    // Caractère de la reverb (= type de salle simulée avant inversion)
    enum Character
    {
        classic = 0,   // l'algorithme v2 (bruit filtré) : gardé pour les anciens projets
        room,          // petite pièce : réflexions précoces, montée serrée qui "claque" sur le transient
        hall,          // grande salle : dense, profonde, légèrement modulée
        plate,         // plaque : très diffuse, brillante, idéale sur les voix
        cloud,         // nuage : énorme et flou, le souffle culmine juste avant le transient
        numCharacters
    };

    inline juce::StringArray characterNames() { return { "Classic", "Room", "Hall", "Plate", "Cloud" }; }
}

// Paramètres qui définissent la réponse impulsionnelle (IR) inversée.
struct IRSettings
{
    int   lengthSamples = 0;   // durée de la queue de reverb (= durée de la montée)
    int   gapSamples    = 0;   // silence entre la fin de la montée et le transient
    float shape         = 0.5f; // 0 = montée progressive, 1 = montée tardive et sèche
    float tone          = 0.5f; // 0 = sombre, 1 = brillant
    float lowCutHz      = 150.0f;
    float width         = 1.0f; // 0 = mono, 1 = stéréo large
    int   character     = IRBuilder::hall;

    bool operator== (const IRSettings& o) const
    {
        return lengthSamples == o.lengthSamples && gapSamples == o.gapSamples
            && shape == o.shape && tone == o.tone && lowCutHz == o.lowCutHz && width == o.width
            && character == o.character;
    }
    bool operator!= (const IRSettings& o) const { return ! (*this == o); }
};

namespace IRBuilder
{
    // Construit une IR stéréo de reverb synthétique, puis l'inverse dans le temps.
    // Convoluer un signal avec cette IR donne la "montée" de reverb qui culmine
    // à la fin de l'IR : avec une latence compensée égale à (longueur - 1 + gap),
    // la montée se termine pile sur le transient (ou "gap" ms avant).
    juce::AudioBuffer<float> build (const IRSettings& s, double sampleRate);

    // Enveloppe (0..1) sur nbBins points, pour l'affichage.
    std::vector<float> envelope (const juce::AudioBuffer<float>& ir, int nbBins);

    // Vraie forme d'onde pour l'affichage : (min, max) par colonne, normalisés sur le pic (-1..1).
    // Taille = 2 * nbCols.
    std::vector<float> peaks (const juce::AudioBuffer<float>& buf, int nbCols);
}

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "SwellLang.h"

// ============================================================ Thème + réglages globaux
namespace SwellColours
{
    const juce::Colour bg       { 0xff121214 };
    const juce::Colour panel    { 0xff1b1b1f };
    const juce::Colour track    { 0xff2a2a30 };
    const juce::Colour text     { 0xffecebe8 };
    const juce::Colour dim      { 0xff8e8c94 };
    const juce::Colour label    { 0xffb9b7bf };
    const juce::Colour rec      { 0xffe5484d };

    juce::Colour accent();          // couleur choisie dans Settings
    juce::Colour accent2();         // variante claire
    void setAccent (juce::Colour);

    struct Swatch { const char* name; juce::uint32 argb; };
    const std::vector<Swatch>& swatches();
}

// Réglages de l'interface, partagés par toutes les instances (couleur, taille, infobulles)
namespace SwellSettings
{
    juce::PropertiesFile& file();
}

// ============================================================ LookAndFeel
class SwellLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SwellLookAndFeel();
    void refreshColours();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    juce::Font getPopupMenuFont() override;
};

// ============================================================ Onglets de caractère (texte simple, soulignement)
class CharacterTabs : public juce::Component, public juce::TooltipClient
{
public:
    explicit CharacterTabs (juce::RangedAudioParameter& param);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
private:
    int tabAt (int x) const;
    std::vector<juce::Rectangle<float>> tabRects() const;
    std::vector<int> order;          // ordre d'affichage (Classic en dernier)
    int selected = 0;
    juce::ParameterAttachment attachment;
};

// ============================================================ Zone principale : le clip (ou la montée), glissable
class ClipView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ClipView (SwellAudioProcessor& p) : proc (p) { setRepaintsOnMouseActivity (true); }
    void setClip (const juce::File& f, std::vector<float> envelope);
    void setRiseEnvelope (std::vector<float> e) { rise = std::move (e); repaint(); }
    void setHighlight (bool h) { highlight = h; repaint(); }
    void setPlayhead (float pos, float clipFrac);
    void setStatus (const juce::String& s) { status = s; repaint(); }
    bool hasClip() const { return file.existsAsFile(); }
    void startDrag();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onClickEmpty;
private:
    SwellAudioProcessor& proc;
    juce::File file;
    std::vector<float> env, rise;
    juce::String status;
    bool highlight = false, dragging = false;
    float playhead = -1.0f, clipFraction = 1.0f;
};

// ============================================================ Bouton d'action (icône + texte)
class ActionButton : public juce::TextButton
{
public:
    enum class Icon { record, play, drag };
    ActionButton (const juce::String& name, Icon i) : juce::TextButton (name), icon (i) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    void setPrimary (bool p) { primary = p; repaint(); }
    void setRecording (bool r) { if (r != recording) { recording = r; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void()> onDragOut;   // bouton "Drag" : glisser démarre le drag & drop
private:
    Icon icon;
    bool primary = false, recording = false, dragStarted = false;
};

// ============================================================ Fenêtres superposées
class OverlayPanel : public juce::Component
{
public:
    explicit OverlayPanel (const juce::String& title);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onClose;
    void setCardHeight (int h) { cardHeight = h; }
protected:
    juce::Rectangle<int> getContentArea() const { return content; }
    virtual void layoutContent (juce::Rectangle<int>) {}
private:
    juce::String title;
    juce::TextButton closeButton { swell::tr ("Close", "Fermer", "Cerrar") };
    juce::Rectangle<int> card, content;
    int cardHeight = 0;
};

class HelpOverlay : public OverlayPanel
{
public:
    HelpOverlay();
protected:
    void layoutContent (juce::Rectangle<int>) override;
private:
    juce::TextEditor text;
};

class SettingsOverlay : public OverlayPanel
{
public:
    SettingsOverlay();
    void paint (juce::Graphics&) override;
    std::function<void (juce::Colour)> onAccent;
    std::function<void (float)> onScale;
    std::function<void (bool)> onTooltips;
    void setCurrent (juce::Colour accent, float scale, bool tooltips);
    void setInfo (const juce::String& s) { info = s; repaint(); }   // latence, durée, tempo
protected:
    void layoutContent (juce::Rectangle<int>) override;
private:
    juce::OwnedArray<juce::TextButton> swatchButtons, scaleButtons;
    juce::ToggleButton tooltipToggle { swell::tr ("Show tooltips", "Afficher les infobulles", "Mostrar ayudas") };
    juce::Rectangle<int> colourLabel, scaleLabel, otherLabel;
    juce::Colour currentAccent;
    float currentScale = 1.0f;
    juce::String info;
};

// ============================================================ Vue principale (taille de référence 640x540)
class SwellMainView : public juce::Component,
                      public juce::DragAndDropContainer,
                      public juce::FileDragAndDropTarget,
                      private juce::Timer
{
public:
    static constexpr int designW = 640, designH = 540;

    SwellMainView (SwellAudioProcessor&, SwellLookAndFeel&);
    ~SwellMainView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { clip.setHighlight (true); }
    void fileDragExit (const juce::StringArray&) override              { clip.setHighlight (false); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    std::function<void (float)> onScaleChange;
    std::function<void (bool)>  onTooltipsChange;

    void showHelp();
    void showSettings();
    void setMoreOpen (bool open);

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    void setupKnob (Knob&, const juce::String& paramId, const juce::String& name, const juce::String& tip);
    void updateVisibility();
    void showPresetMenu();
    void showMainMenu();
    void stepPreset (int delta);
    void savePresetDialog();
    void chooseFile();
    void applyAccent (juce::Colour c);

    SwellAudioProcessor& proc;
    SwellLookAndFeel& lnf;
    juce::Image logoS;

    // Réglages : 6 principaux, et 6 "More" à la même place quand on l'ouvre
    Knob length, division, shape, tone, width, duck, mix;
    Knob lowCut, output, gap, gate, gateDepth, gateSmooth;
    std::array<Knob*, 6> mainKnobs { &length, &shape, &tone, &width, &duck, &mix };
    std::array<Knob*, 6> moreKnobs { &lowCut, &gap, &gate, &gateDepth, &gateSmooth, &output };
    bool moreOpen = false;

    CharacterTabs character;
    juce::ToggleButton syncButton { "Sync" };
    juce::ToggleButton moreButton { swell::tr ("More", "Plus", "Más") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;

    // En-tête
    juce::TextButton prevPreset, nextPreset, presetButton { "Init" }, menuButton;

    // Clip + actions
    ClipView clip;
    ActionButton captureButton { swell::tr ("Capture", "Capturer", "Capturar"), ActionButton::Icon::record };
    ActionButton playButton    { swell::tr ("Preview", "Écouter", "Escuchar"), ActionButton::Icon::play };
    ActionButton dragButton    { swell::tr ("Drag to playlist", "Glisser le clip", "Arrastrar el clip"), ActionButton::Icon::drag };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> knobArea;

    std::unique_ptr<HelpOverlay> help;
    std::unique_ptr<SettingsOverlay> settings;

    int lastDisplayVersion = -1, lastRenderVersion = -1, blink = 0;
    bool snapshotChecked = false;
    juce::String lastPresetName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwellMainView)
};

// ============================================================ Éditeur (redimensionnable)
class SwellAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SwellAudioProcessorEditor (SwellAudioProcessor&);
    ~SwellAudioProcessorEditor() override;
    void resized() override;
    void setUIScale (float s);

private:
    SwellLookAndFeel lnf;
    SwellMainView view;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    void setTooltipsEnabled (bool b);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwellAudioProcessorEditor)
};

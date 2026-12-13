#include "PluginEditor.h"
#include "BinaryData.h"
#include "SwellLang.h"

using namespace juce;


// ============================================================ Thème
namespace
{
    Colour gAccent { 0xffff7a3d };
}

Colour SwellColours::accent()  { return gAccent; }
Colour SwellColours::accent2() { return gAccent.interpolatedWith (Colours::white, 0.3f); }
void   SwellColours::setAccent (Colour c) { gAccent = c; }

const std::vector<SwellColours::Swatch>& SwellColours::swatches()
{
    static const std::vector<Swatch> s {
        { "Orange",  0xffff7a3d }, { "Red",     0xffef4444 }, { "Pink",    0xffec4899 },
        { "Purple",  0xff8b5cf6 }, { "Blue",    0xff3b82f6 }, { "Cyan",    0xff22d3ee },
        { "Green",   0xff22c55e }, { "Gold",    0xfff5b301 }, { "White",   0xffe8e6e1 },
    };
    return s;
}

PropertiesFile& SwellSettings::file()
{
    static PropertiesFile pf ([]
    {
        PropertiesFile::Options o;
        o.applicationName     = "Swell Reverse";
        o.filenameSuffix      = ".settings";
        o.folderName          = "Swell Reverse";
        o.osxLibrarySubFolder = "Application Support";
        o.millisecondsBeforeSaving = 0;   // sauvegarde immédiate
        return o;
    }());
    return pf;
}


// ============================================================ LookAndFeel
SwellLookAndFeel::SwellLookAndFeel() { refreshColours(); }

void SwellLookAndFeel::refreshColours()
{
    setColour (Slider::textBoxTextColourId,       SwellColours::text);
    setColour (Slider::textBoxOutlineColourId,    Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId,  SwellColours::accent().withAlpha (0.4f));
    setColour (Label::textColourId,               SwellColours::dim);
    setColour (PopupMenu::backgroundColourId,     SwellColours::panel);
    setColour (PopupMenu::textColourId,           SwellColours::text);
    setColour (PopupMenu::headerTextColourId,     SwellColours::dim);
    setColour (PopupMenu::highlightedBackgroundColourId, SwellColours::track);
    setColour (PopupMenu::highlightedTextColourId, SwellColours::text);
    setColour (TextButton::buttonColourId,        SwellColours::panel);
    setColour (TextButton::textColourOffId,       SwellColours::text);
    setColour (TextButton::textColourOnId,        SwellColours::text);
    setColour (AlertWindow::backgroundColourId,   SwellColours::panel);
    setColour (AlertWindow::textColourId,         SwellColours::text);
    setColour (AlertWindow::outlineColourId,      SwellColours::track);
    setColour (TextEditor::backgroundColourId,    SwellColours::bg);
    setColour (TextEditor::textColourId,          SwellColours::text);
    setColour (TextEditor::outlineColourId,       SwellColours::track);
    setColour (TextEditor::focusedOutlineColourId, SwellColours::dim);
    setColour (TextEditor::highlightColourId,     SwellColours::accent().withAlpha (0.35f));
    setColour (ScrollBar::thumbColourId,          SwellColours::track.brighter (0.2f));
    setColour (TooltipWindow::backgroundColourId, SwellColours::panel.brighter (0.05f));
    setColour (TooltipWindow::textColourId,       SwellColours::text);
    setColour (TooltipWindow::outlineColourId,    SwellColours::track);
}

// Bouton rotatif : un arc fin, un point. Rien d'autre.
void SwellLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  centre = bounds.getCentre();
    const float lineW  = 2.5f;
    const float arcR   = radius - lineW;
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const float alpha  = s.isEnabled() ? 1.0f : 0.3f;
    const bool  hover  = s.isMouseOverOrDragging() && s.isEnabled();

    Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (SwellColours::track.withAlpha (alpha));
    g.strokePath (bgArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        Path valArc;
        valArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (SwellColours::accent().withAlpha (alpha));
        g.strokePath (valArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float bodyR = arcR - 7.0f;
    g.setColour ((hover ? SwellColours::track.brighter (0.08f) : SwellColours::track).withAlpha (alpha));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    const float dotDist = bodyR - 6.0f;
    const Point<float> dot (centre.x + dotDist * std::sin (angle), centre.y - dotDist * std::cos (angle));
    g.setColour (SwellColours::text.withAlpha (alpha));
    g.fillEllipse (dot.x - 2.2f, dot.y - 2.2f, 4.4f, 4.4f);
}

void SwellLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();

    // Case à cocher (réglages)
    if (b.getProperties()["check"])
    {
        auto box = r.removeFromLeft (r.getHeight()).withSizeKeepingCentre (14.0f, 14.0f);
        g.setColour (on ? SwellColours::accent() : (highlighted ? SwellColours::dim : SwellColours::track.brighter (0.3f)));
        g.drawRoundedRectangle (box, 3.0f, 1.4f);
        if (on)
        {
            Path tick;
            tick.startNewSubPath (box.getX() + 3.0f, box.getCentreY());
            tick.lineTo (box.getX() + 6.0f, box.getBottom() - 3.5f);
            tick.lineTo (box.getRight() - 3.0f, box.getY() + 3.5f);
            g.strokePath (tick, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.setColour (SwellColours::text);
        g.setFont (FontOptions (13.0f));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (4.0f), Justification::centredLeft);
        return;
    }

    // Interrupteur texte (Sync, More) : un petit point + le mot
    const float d = 6.0f;
    auto dotArea = r.removeFromLeft (d + 8.0f);
    const auto dot = Rectangle<float> (d, d).withCentre ({ dotArea.getX() + d * 0.5f + 1.0f, r.getCentreY() });
    if (on)
    {
        g.setColour (SwellColours::accent());
        g.fillEllipse (dot);
    }
    else
    {
        g.setColour (SwellColours::dim);
        g.drawEllipse (dot.reduced (0.5f), 1.2f);
    }
    g.setColour (on || highlighted ? SwellColours::text : SwellColours::dim);
    g.setFont (FontOptions (13.0f));
    g.drawText (b.getButtonText(), r, Justification::centredLeft);
}

void SwellLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour& colour, bool highlighted, bool down)
{
    if (b.getProperties()["flat"])
    {
        if (highlighted || down)
        {
            g.setColour (SwellColours::track.withAlpha (down ? 0.9f : 0.6f));
            g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 5.0f);
        }
        return;
    }
    auto c = colour;
    if (down)             c = c.brighter (0.12f);
    else if (highlighted) c = c.brighter (0.06f);
    g.setColour (c.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 6.0f);
}

void SwellLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool highlighted, bool)
{
    const bool flat = b.getProperties()["flat"];
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour ((flat && ! highlighted ? SwellColours::label : SwellColours::text)
                     .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred, true);
}

Font SwellLookAndFeel::getTextButtonFont (TextButton& b, int)
{
    const float size = b.getProperties().contains ("fontSize") ? (float) b.getProperties()["fontSize"] : 13.0f;
    return FontOptions (size);
}

Font SwellLookAndFeel::getPopupMenuFont()
{
    return FontOptions (14.0f);
}

Rectangle<int> SwellLookAndFeel::getTooltipBounds (const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
{
    AttributedString s;
    s.append (tipText, FontOptions (13.0f), SwellColours::text);
    TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, 240.0f);
    const int w = (int) tl.getWidth() + 20, h = (int) tl.getHeight() + 14;
    return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                           screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6)  : screenPos.y + 6,
                           w, h).constrainedWithin (parentArea);
}

void SwellLookAndFeel::drawTooltip (Graphics& g, const String& text, int w, int h)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h);
    g.setColour (findColour (TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (SwellColours::track);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    AttributedString s;
    s.setJustification (Justification::centredLeft);
    s.append (text, FontOptions (13.0f), SwellColours::text);
    TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, 240.0f);
    tl.draw (g, r.reduced (10.0f, 7.0f));
}

// ============================================================ Onglets de caractère
// Infobulle de chaque caractère, dans l'ordre des valeurs du paramètre (classic, room, hall, plate, cloud)
static const std::array<const char*, 3> characterTips[] = {
    { "The original Swell v2 sound.", "Le son d'origine de Swell v2.", "El sonido original de Swell v2." },
    { "Small room. Tight rise that flams into the hit.", "Petite pièce. Montée serrée qui vient flammer sur le coup.", "Sala pequeña. Subida corta que hace flam con el golpe." },
    { "Big, dense hall. The all-rounder.", "Grande salle dense. La polyvalente.", "Sala grande y densa. La todoterreno." },
    { "Bright, silky plate. Great on vocals and snares.", "Plate brillante et soyeuse. Idéale sur voix et caisses claires.", "Plate brillante y sedosa. Ideal en voces y cajas." },
    { "Huge, blurry wash that breathes in before the hit.", "Nappe immense et floue qui inspire avant le coup.", "Nube enorme y difusa que respira antes del golpe." }
};

CharacterTabs::CharacterTabs (RangedAudioParameter& param)
    : order { IRBuilder::room, IRBuilder::hall, IRBuilder::plate, IRBuilder::cloud, IRBuilder::classic },
      attachment (param, [this] (float v) { selected = roundToInt (v); repaint(); })
{
    attachment.sendInitialUpdate();
    setRepaintsOnMouseActivity (true);
}

std::vector<Rectangle<float>> CharacterTabs::tabRects() const
{
    std::vector<Rectangle<float>> rects;
    const Font f (FontOptions (14.0f));
    const auto names = IRBuilder::characterNames();
    float x = 0.0f;
    for (int c : order)
    {
        const float w = GlyphArrangement::getStringWidth (f, names[c]);
        rects.push_back ({ x, 0.0f, w, (float) getHeight() });
        x += w + 22.0f;
    }
    return rects;
}

int CharacterTabs::tabAt (int x) const
{
    const auto rects = tabRects();
    for (size_t i = 0; i < rects.size(); ++i)
        if (rects[i].expanded (11.0f, 0.0f).contains ((float) x, 1.0f))
            return order[i];
    return -1;
}

String CharacterTabs::getTooltip()
{
    const int c = tabAt (getMouseXYRelative().x);
    return isPositiveAndBelow (c, (int) std::size (characterTips)) ? swell::tr (characterTips[c][0], characterTips[c][1], characterTips[c][2]) : String();
}

void CharacterTabs::mouseDown (const MouseEvent& e)
{
    const int c = tabAt (e.x);
    if (c >= 0 && c != selected)
        attachment.setValueAsCompleteGesture ((float) c);
}

void CharacterTabs::paint (Graphics& g)
{
    const auto rects = tabRects();
    const auto names = IRBuilder::characterNames();
    const int hovered = isMouseOver() ? tabAt (getMouseXYRelative().x) : -1;
    g.setFont (FontOptions (14.0f));
    for (size_t i = 0; i < rects.size(); ++i)
    {
        const int c = order[i];
        const bool on = c == selected;
        g.setColour (on ? SwellColours::text : (c == hovered ? SwellColours::label : SwellColours::dim));
        g.drawText (names[c], rects[i], Justification::centredLeft);
        if (on)
        {
            g.setColour (SwellColours::accent());
            g.fillRoundedRectangle (rects[i].getX(), rects[i].getBottom() - 2.0f, rects[i].getWidth(), 2.0f, 1.0f);
        }
    }
}

// ============================================================ Zone du clip
void ClipView::setClip (const File& f, std::vector<float> envelope)
{
    file = f;
    env = std::move (envelope);
    repaint();
}

void ClipView::setPlayhead (float pos, float clipFrac)
{
    if (pos != playhead || clipFrac != clipFraction)
    {
        playhead = pos;
        clipFraction = clipFrac;
        repaint();
    }
}

// Vraie forme d'onde, comme dans un DAW : un trait vertical (min -> max) par colonne de pixels.
static void drawWaveform (Graphics& g, const std::vector<float>& pk, Rectangle<float> area, Colour c)
{
    const int cols = (int) pk.size() / 2;
    if (cols < 2)
        return;
    const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
    const int px = jmax (1, (int) area.getWidth());
    g.setColour (c);
    for (int x = 0; x < px; ++x)
    {
        // regroupe les colonnes qui tombent sur ce pixel
        const int c0 = x * cols / px, c1 = jmax (c0 + 1, (x + 1) * cols / px);
        float mn = 0.0f, mx = 0.0f;
        for (int i = c0; i < c1 && i < cols; ++i)
        {
            mn = jmin (mn, pk[(size_t) i * 2]);
            mx = jmax (mx, pk[(size_t) i * 2 + 1]);
        }
        const float top = mid - mx * half, bottom = mid - mn * half;
        g.fillRect (area.getX() + (float) x, top, 1.0f, jmax (1.0f, bottom - top));
    }
    // ligne du zéro
    g.setColour (c.withMultipliedAlpha (0.5f));
    g.fillRect (area.getX(), mid - 0.5f, area.getWidth(), 1.0f);
}

void ClipView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (SwellColours::panel);
    g.fillRoundedRectangle (r, 10.0f);

    auto wave = r.reduced (22.0f, 26.0f);
    const bool ready = hasClip();

    if (ready && env.size() > 1)
    {
        drawWaveform (g, env, wave, SwellColours::accent().withAlpha (isMouseOver() ? 1.0f : 0.9f));

        if (playhead >= 0.0f && clipFraction > 0.0f && playhead / clipFraction <= 1.0f)
        {
            const float x = wave.getX() + wave.getWidth() * (playhead / clipFraction);
            g.setColour (SwellColours::text);
            g.fillRect (x - 0.75f, r.getY() + 14.0f, 1.5f, r.getHeight() - 28.0f);
        }
    }
    else
    {
        // Pas encore de clip : la forme de la montée, en discret
        if (rise.size() > 1)
            drawWaveform (g, rise, wave, SwellColours::track.brighter (0.15f));
        g.setColour (SwellColours::text);
        g.setFont (FontOptions (15.0f));
        g.drawText (swell::tr ("Drop a sample here", "Dépose un sample ici", "Suelta un sample aquí"), r.withTrimmedBottom (r.getHeight() * 0.5f - 2.0f).withTrimmedTop (r.getHeight() * 0.5f - 22.0f),
                    Justification::centred);
        g.setColour (SwellColours::dim);
        g.setFont (FontOptions (13.0f));
        g.drawText (swell::tr ("or click to load, or Capture your track", "ou clique pour en charger un, ou capture ta piste", "o haz clic para cargar uno, o captura tu pista"), r.withTrimmedTop (r.getHeight() * 0.5f + 2.0f).withHeight (20.0f),
                    Justification::centred);
    }

    // Repère du transient : la fin du clip tombe ici
    {
        const float x = wave.getRight();   // collé à la fin du clip : pas de faux espace
        g.setColour (SwellColours::label.withAlpha (ready ? 0.9f : 0.4f));
        g.fillRect (x - 0.75f, r.getY() + 14.0f, 1.5f, r.getHeight() - 28.0f);
    }

    if (status.isNotEmpty())
    {
        g.setColour (SwellColours::dim);
        g.setFont (FontOptions (12.0f));
        g.drawText (status, r.reduced (14.0f, 8.0f).removeFromBottom (16.0f), Justification::centredLeft);
    }

    if (highlight)
    {
        g.setColour (SwellColours::accent());
        g.drawRoundedRectangle (r.reduced (1.0f), 10.0f, 1.5f);
    }
}

void ClipView::startDrag()
{
    if (! hasClip())
        return;
    DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

void ClipView::mouseDown (const MouseEvent&) { dragging = false; }

void ClipView::mouseDrag (const MouseEvent& e)
{
    if (dragging || ! hasClip() || e.getDistanceFromDragStart() < 6)
        return;
    dragging = true;
    startDrag();
}

void ClipView::mouseUp (const MouseEvent& e)
{
    if (! dragging && ! hasClip() && e.getDistanceFromDragStart() < 4 && onClickEmpty)
        onClickEmpty();
}

// ============================================================ Boutons d'action
void ActionButton::paintButton (Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat();
    const float alpha = isEnabled() ? 1.0f : 0.35f;

    Colour bg = SwellColours::panel, ink = SwellColours::text;
    if (recording)    { bg = SwellColours::rec;      ink = SwellColours::text; }
    else if (primary) { bg = SwellColours::accent(); ink = SwellColours::bg; }
    if (isEnabled())
    {
        if (down)             bg = bg.brighter (0.12f);
        else if (highlighted) bg = bg.brighter (0.06f);
    }
    g.setColour (bg.withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (r, 6.0f);

    const Font f (FontOptions (13.0f, Font::bold));
    const float textW = GlyphArrangement::getStringWidth (f, getButtonText());
    const float iconW = 12.0f, gapW = 8.0f;
    const float startX = r.getCentreX() - (iconW + gapW + textW) * 0.5f;
    const auto icon = Rectangle<float> (startX, r.getCentreY() - iconW * 0.5f, iconW, iconW);

    switch (this->icon)
    {
        case Icon::record:
            g.setColour ((recording ? SwellColours::text : SwellColours::rec).withMultipliedAlpha (alpha));
            g.fillEllipse (icon.reduced (1.5f));
            break;
        case Icon::play:
            g.setColour (ink.withMultipliedAlpha (alpha));
            if ((bool) getProperties()["showStop"])   // état mis par l'éditeur, pas le texte affiché (traduit)
                g.fillRoundedRectangle (icon.reduced (2.0f), 1.5f);
            else
            {
                Path p;
                p.addTriangle (icon.getX() + 2.0f, icon.getY() + 1.0f, icon.getX() + 2.0f, icon.getBottom() - 1.0f,
                               icon.getRight() - 1.0f, icon.getCentreY());
                g.fillPath (p);
            }
            break;
        case Icon::drag:
            g.setColour (ink.withMultipliedAlpha (alpha));
            for (int row = 0; row < 3; ++row)
                for (int col = 0; col < 2; ++col)
                    g.fillEllipse (icon.getX() + 3.0f + (float) col * 4.5f, icon.getY() + 1.0f + (float) row * 4.5f, 2.4f, 2.4f);
            break;
    }

    g.setColour (ink.withMultipliedAlpha (alpha));
    g.setFont (f);
    g.drawText (getButtonText(), Rectangle<float> (icon.getRight() + gapW, r.getY(), textW + 4.0f, r.getHeight()),
                Justification::centredLeft);
}

void ActionButton::mouseDown (const MouseEvent& e)
{
    dragStarted = false;
    TextButton::mouseDown (e);
}

void ActionButton::mouseDrag (const MouseEvent& e)
{
    TextButton::mouseDrag (e);
    if (onDragOut && ! dragStarted && isEnabled() && e.getDistanceFromDragStart() > 6)
    {
        dragStarted = true;
        onDragOut();
    }
}

// ============================================================ Overlays
OverlayPanel::OverlayPanel (const String& t) : title (t)
{
    closeButton.getProperties().set ("flat", true);
    closeButton.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeButton);
    setWantsKeyboardFocus (true);
}

void OverlayPanel::mouseDown (const MouseEvent& e)
{
    if (! card.contains (e.getPosition()) && onClose)
        onClose();
}

void OverlayPanel::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.55f));
    g.setColour (SwellColours::panel);
    g.fillRoundedRectangle (card.toFloat(), 10.0f);

    g.setColour (SwellColours::text);
    g.setFont (FontOptions (17.0f, Font::bold));
    g.drawText (title, card.reduced (22, 0).removeFromTop (54), Justification::centredLeft);
}

void OverlayPanel::resized()
{
    card = getLocalBounds().reduced (40, 36);
    if (cardHeight > 0)
        card = card.withSizeKeepingCentre (card.getWidth(), jmin (card.getHeight(), cardHeight));
    closeButton.setBounds (card.getRight() - 74, card.getY() + 13, 58, 28);
    content = card.reduced (22, 0).withTrimmedTop (54).withTrimmedBottom (20);
    layoutContent (content);
}

HelpOverlay::HelpOverlay() : OverlayPanel (swell::tr ("How it works", "Mode d'emploi", "Cómo funciona"))
{
    text.setMultiLine (true, true);
    text.setReadOnly (true);
    text.setCaretVisible (false);
    text.setScrollbarsShown (true);
    text.setColour (TextEditor::backgroundColourId, SwellColours::panel);
    text.setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    text.setBorder (BorderSize<int> (0));
    // Titres : lignes courtes sans point (voir la boucle ci-dessous) ; garder cette règle en traduisant.
    const String help = swell::tr (
        "Swell makes a reverse reverb: the reverb rises before your sound and stops right on its attack.\n\n"
        "Make a clip\n"
        "Drop a sample on the big area (or click it to load one). You can also press Capture, then play your track.\n"
        "Turn the knobs: the clip updates by itself. Preview to listen.\n"
        "Drag the clip into your playlist and put its end right where your sound starts.\n\n"
        "Or use it live\n"
        "Put Swell on a mixer track. Your DAW compensates the latency, so the rise lands before each hit.\n\n"
        "Rooms\n"
        "Room is tight, Hall is deep, Plate is bright, Cloud is huge and blurry. Classic is the Swell v2 sound.\n\n"
        "Knobs\n"
        "Length: how long the rise lasts. With Sync on, it follows your tempo (1/16 to 2 bars).\n"
        "Shape: low = long, slow rise. High = late rise that sucks in.\n"
        "Tone: dark to bright.   Width: mono to wide.\n"
        "Duck: the reverb gets out of the way while your sound plays (live only).\n"
        "Mix: 50 % = sound + full reverb, 100 % = reverb only (for a send).\n\n"
        "More\n"
        "Low cut, Gap (silence before the hit), Gate (chops the rise in rhythm), Depth and Smooth for the gate, Output.\n\n"
        "Tips\n"
        "Double-click a knob to reset it. Cmd + drag for fine moves. Clips are saved in Music/Swell Reverse.",

        "Swell crée une reverb inversée : la reverb monte avant ton son et s'arrête pile sur son attaque.\n\n"
        "Créer un clip\n"
        "Dépose un sample sur la grande zone (ou clique dessus pour en charger un). Tu peux aussi appuyer sur Capturer, puis lancer ta piste.\n"
        "Tourne les boutons : le clip se met à jour tout seul. Écouter pour l'entendre.\n"
        "Glisse le clip dans ta playlist et place sa fin pile là où ton son commence.\n\n"
        "Ou en direct\n"
        "Mets Swell sur une piste de ta console. Ton DAW compense la latence : la montée arrive avant chaque coup.\n\n"
        "Les espaces\n"
        "Room est serré, Hall est profond, Plate est brillant, Cloud est immense et flou. Classic est le son de Swell v2.\n\n"
        "Les boutons\n"
        "Durée : la longueur de la montée. Avec Sync, elle suit ton tempo (de 1/16 à 2 mesures).\n"
        "Forme : bas = montée longue et lente. Haut = montée tardive qui aspire.\n"
        "Timbre : de sombre à brillant.   Largeur : de mono à large.\n"
        "Duck : la reverb s'efface pendant que ton son joue (en direct seulement).\n"
        "Mix : 50 % = son + reverb pleine, 100 % = reverb seule (pour un envoi).\n\n"
        "Plus\n"
        "Coupe-bas, Écart (silence avant le coup), Gate (hache la montée en rythme), Profondeur et Douceur du gate, Sortie.\n\n"
        "Astuces\n"
        "Double-clic sur un bouton pour le remettre à sa valeur par défaut. Cmd + glisser pour un réglage fin. Les clips sont enregistrés dans Musique/Swell Reverse.",

        "Swell crea una reverb inversa: la reverb sube antes de tu sonido y se detiene justo en su ataque.\n\n"
        "Crear un clip\n"
        "Suelta un sample en la zona grande (o haz clic en ella para cargar uno). También puedes pulsar Capturar y luego reproducir tu pista.\n"
        "Gira los controles: el clip se actualiza solo. Escuchar para oírlo.\n"
        "Arrastra el clip a tu playlist y coloca su final justo donde empieza tu sonido.\n\n"
        "O en directo\n"
        "Pon Swell en una pista del mezclador. Tu DAW compensa la latencia, así que la subida llega antes de cada golpe.\n\n"
        "Los espacios\n"
        "Room es corta, Hall es profunda, Plate es brillante, Cloud es enorme y difusa. Classic es el sonido de Swell v2.\n\n"
        "Los controles\n"
        "Duración: cuánto dura la subida. Con Sync activado, sigue tu tempo (de 1/16 a 2 compases).\n"
        "Forma: bajo = subida larga y lenta. Alto = subida tardía que aspira.\n"
        "Tono: de oscuro a brillante.   Anchura: de mono a amplio.\n"
        "Duck: la reverb se aparta mientras suena tu sonido (solo en directo).\n"
        "Mezcla: 50 % = sonido + reverb completa, 100 % = solo reverb (para un envío).\n\n"
        "Más\n"
        "Corte de graves, Pausa (silencio antes del golpe), Gate (corta la subida en ritmo), Profundidad y Suavidad del gate, Salida.\n\n"
        "Consejos\n"
        "Doble clic en un control para restablecerlo. Cmd + arrastrar para ajustes finos. Los clips se guardan en Música/Swell Reverse.");
    for (auto& line : StringArray::fromLines (help))
    {
        const bool heading = line.isNotEmpty() && line.length() < 18 && ! line.containsChar ('.');
        text.setFont (heading ? FontOptions (14.0f, Font::bold) : FontOptions (14.0f));
        text.setColour (TextEditor::textColourId, heading ? SwellColours::text : SwellColours::label);
        text.insertTextAtCaret (line + "\n");
    }
    text.moveCaretToTop (false);
    addAndMakeVisible (text);
}

void HelpOverlay::layoutContent (Rectangle<int> area)
{
    text.setBounds (area);
}

SettingsOverlay::SettingsOverlay() : OverlayPanel (swell::tr ("Settings", "Réglages", "Ajustes"))
{
    setCardHeight (330);
    // Noms des couleurs affichés en infobulle, dans l'ordre de SwellColours::swatches()
    static const std::array<const char*, 3> colourNames[] {
        { "Orange", "Orange", "Naranja" }, { "Red", "Rouge", "Rojo" }, { "Pink", "Rose", "Rosa" },
        { "Purple", "Violet", "Morado" }, { "Blue", "Bleu", "Azul" }, { "Cyan", "Cyan", "Cian" },
        { "Green", "Vert", "Verde" }, { "Gold", "Or", "Dorado" }, { "White", "Blanc", "Blanco" },
    };
    for (auto& s : SwellColours::swatches())
    {
        auto* b = swatchButtons.add (new TextButton());
        const Colour c (s.argb);
        const auto index = (size_t) swatchButtons.size() - 1;
        b->setTooltip (index < std::size (colourNames) ? swell::tr (colourNames[index][0], colourNames[index][1], colourNames[index][2]) : String (s.name));
        b->setColour (TextButton::buttonColourId, c);
        b->onClick = [this, c] { currentAccent = c; if (onAccent) onAccent (c); repaint(); };
        addAndMakeVisible (b);
    }
    for (float s : { 0.75f, 1.0f, 1.25f, 1.5f })
    {
        auto* b = scaleButtons.add (new TextButton (String (roundToInt (s * 100)) + " %"));
        b->onClick = [this, s] { currentScale = s; if (onScale) onScale (s); repaint(); };
        addAndMakeVisible (b);
    }
    tooltipToggle.getProperties().set ("check", true);
    tooltipToggle.onClick = [this] { if (onTooltips) onTooltips (tooltipToggle.getToggleState()); };
    addAndMakeVisible (tooltipToggle);
}

void SettingsOverlay::setCurrent (Colour a, float s, bool tips)
{
    currentAccent = a;
    currentScale = s;
    tooltipToggle.setToggleState (tips, dontSendNotification);
    repaint();
}

void SettingsOverlay::layoutContent (Rectangle<int> area)
{
    colourLabel = area.removeFromTop (22);
    auto row = area.removeFromTop (30);
    for (auto* b : swatchButtons)
    {
        b->setBounds (row.removeFromLeft (30));
        row.removeFromLeft (10);
    }
    area.removeFromTop (20);

    scaleLabel = area.removeFromTop (22);
    row = area.removeFromTop (30);
    for (auto* b : scaleButtons)
    {
        b->setBounds (row.removeFromLeft (70));
        row.removeFromLeft (8);
    }
    area.removeFromTop (20);
    tooltipToggle.setBounds (area.removeFromTop (28).removeFromLeft (180));
}

void SettingsOverlay::paint (Graphics& g)
{
    OverlayPanel::paint (g);
    g.setColour (SwellColours::dim);
    g.setFont (FontOptions (13.0f));
    g.drawText (swell::tr ("Colour", "Couleur", "Color"), colourLabel, Justification::centredLeft);
    g.drawText (swell::tr ("Window size", "Taille de la fenêtre", "Tamaño de la ventana"), scaleLabel, Justification::centredLeft);

    // repère de la sélection courante
    g.setColour (SwellColours::text);
    for (int i = 0; i < swatchButtons.size(); ++i)
        if (Colour (SwellColours::swatches()[(size_t) i].argb) == currentAccent)
            g.drawRoundedRectangle (swatchButtons[i]->getBounds().toFloat().expanded (3.0f), 8.0f, 1.5f);
    for (int i = 0; i < scaleButtons.size(); ++i)
        if (std::abs (currentScale - (0.75f + 0.25f * (float) i)) < 0.01f)
            g.drawRoundedRectangle (scaleButtons[i]->getBounds().toFloat().expanded (2.0f), 8.0f, 1.2f);

    g.setColour (SwellColours::dim);
    g.setFont (FontOptions (12.0f));
    auto bottom = getContentArea().removeFromBottom (36);
    g.drawText (info, bottom.removeFromTop (18), Justification::centredLeft);
    g.drawText ("Swell Reverse Reverb  v" + String (SWELL_VERSION) + String (CharPointer_UTF8 ("  \xc2\xb7  by @sevyondatracks")), bottom, Justification::centredLeft);
}

// ============================================================ Vue principale
SwellMainView::SwellMainView (SwellAudioProcessor& p, SwellLookAndFeel& l)
    : proc (p), lnf (l), character (*p.apvts.getParameter (ParamID::character)), clip (p)
{
    logoS = ImageCache::getFromMemory (BinaryData::logo_s_png, BinaryData::logo_s_pngSize);

    setupKnob (length,     ParamID::length,     swell::tr ("Length", "Durée", "Duración"), swell::tr ("How long the rise lasts, in seconds.", "Durée de la montée, en secondes.", "Duración de la subida, en segundos."));
    setupKnob (division,   ParamID::division,   swell::tr ("Length", "Durée", "Duración"), swell::tr ("How long the rise lasts, locked to your tempo.", "Durée de la montée, calée sur ton tempo.", "Duración de la subida, sincronizada con tu tempo."));
    division.label.setVisible (false);
    setupKnob (shape,      ParamID::shape,      swell::tr ("Shape", "Forme", "Forma"), swell::tr ("Low: long, slow rise. High: late rise that sucks in.", "Bas : montée longue et lente. Haut : montée tardive qui aspire.", "Bajo: subida larga y lenta. Alto: subida tardía que aspira."));
    setupKnob (tone,       ParamID::tone,       swell::tr ("Tone", "Timbre", "Tono"), swell::tr ("Dark to bright.", "De sombre à brillant.", "De oscuro a brillante."));
    setupKnob (width,      ParamID::width,      swell::tr ("Width", "Largeur", "Anchura"), swell::tr ("Mono to wide stereo.", "Du mono à la stéréo large.", "De mono a estéreo amplio."));
    setupKnob (duck,       ParamID::duck,       "Duck", swell::tr ("Pushes the reverb down while your sound plays.", "Baisse la reverb pendant que ton son joue.", "Baja la reverb mientras suena tu sonido."));
    setupKnob (mix,        ParamID::mix,        swell::tr ("Mix", "Mix", "Mezcla"), swell::tr ("50 %: sound + full reverb. 100 %: reverb only.", "50 % : son + reverb pleine. 100 % : reverb seule.", "50 %: sonido + reverb completa. 100 %: solo reverb."));
    setupKnob (lowCut,     ParamID::lowCut,     swell::tr ("Low cut", "Coupe-bas", "Corte graves"), swell::tr ("Cleans the low end of the reverb.", "Nettoie le bas de la reverb.", "Limpia los graves de la reverb."));
    setupKnob (gap,        ParamID::gap,        swell::tr ("Gap", "Écart", "Pausa"), swell::tr ("Short silence between the rise and the hit.", "Court silence entre la montée et le coup.", "Breve silencio entre la subida y el golpe."));
    setupKnob (gate,       ParamID::gate,       "Gate", swell::tr ("Chops the rise in rhythm. Off = smooth rise.", "Hache la montée en rythme. Coupé = montée continue.", "Corta la subida en ritmo. Apagado = subida continua."));
    setupKnob (gateDepth,  ParamID::gateDepth,  swell::tr ("Depth", "Profondeur", "Profundidad"), swell::tr ("How hard the gate chops.", "Intensité du gate.", "Intensidad del gate."));
    setupKnob (gateSmooth, ParamID::gateSmooth, swell::tr ("Smooth", "Douceur", "Suavidad"), swell::tr ("0 %: hard cut. 100 %: soft wave.", "0 % : coupure franche. 100 % : vague douce.", "0 %: corte seco. 100 %: onda suave."));
    setupKnob (output,     ParamID::output,     swell::tr ("Output", "Sortie", "Salida"), swell::tr ("Output level (also used for clips).", "Niveau de sortie (appliqué aussi aux clips).", "Nivel de salida (también para los clips)."));

    addAndMakeVisible (character);

    syncButton.setTooltip (swell::tr ("Lock the rise length to your DAW tempo.", "Cale la durée de la montée sur le tempo du DAW.", "Sincroniza la duración de la subida con el tempo del DAW."));
    addAndMakeVisible (syncButton);
    syncAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ParamID::sync, syncButton);
    syncButton.onStateChange = [this] { updateVisibility(); };

    moreButton.setClickingTogglesState (true);
    moreButton.setTooltip (swell::tr ("Low cut, gap, gate and output.", "Coupe-bas, écart, gate et sortie.", "Corte de graves, pausa, gate y salida."));
    moreButton.onClick = [this] { setMoreOpen (moreButton.getToggleState()); };
    addAndMakeVisible (moreButton);

    // En-tête : preset au centre-droite, menu à droite
    prevPreset.setButtonText (String (CharPointer_UTF8 ("\xe2\x80\xb9")));
    nextPreset.setButtonText (String (CharPointer_UTF8 ("\xe2\x80\xba")));
    menuButton.setButtonText (String (CharPointer_UTF8 ("\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2")));
    for (auto* b : { &prevPreset, &nextPreset, &presetButton, &menuButton })
    {
        b->getProperties().set ("flat", true);
        addAndMakeVisible (b);
    }
    prevPreset.getProperties().set ("fontSize", 20.0f);
    nextPreset.getProperties().set ("fontSize", 20.0f);
    menuButton.getProperties().set ("fontSize", 10.0f);
    presetButton.getProperties().set ("fontSize", 14.0f);
    prevPreset.onClick   = [this] { stepPreset (-1); };
    nextPreset.onClick   = [this] { stepPreset (+1); };
    presetButton.onClick = [this] { showPresetMenu(); };
    menuButton.onClick   = [this] { showMainMenu(); };
    presetButton.setTooltip ("Presets");
    menuButton.setTooltip (swell::tr ("Save preset, folders, help, settings", "Enregistrer un preset, dossiers, aide, réglages", "Guardar preset, carpetas, ayuda, ajustes"));

    // Clip + actions
    addAndMakeVisible (clip);
    clip.onClickEmpty = [this] { chooseFile(); };
    captureButton.onClick = [this] { proc.toggleCapture(); };
    captureButton.setTooltip (swell::tr ("Arm, then press play in your DAW. Recording starts on the first sound and stops with playback.", "Arme, puis lance la lecture dans ton DAW. L'enregistrement démarre au premier son et s'arrête avec la lecture.", "Arma y luego pulsa play en tu DAW. La grabación empieza con el primer sonido y se detiene con la reproducción."));
    playButton.onClick = [this] { proc.togglePreview(); };
    playButton.setTooltip (swell::tr ("Listen to the clip, followed by your sound.", "Écoute le clip, suivi de ton son.", "Escucha el clip, seguido de tu sonido."));
    dragButton.setPrimary (true);
    dragButton.onDragOut = [this] { clip.startDrag(); };
    dragButton.setTooltip (swell::tr ("Drag this into your playlist. The end of the clip lands on the hit.", "Glisse ce bouton dans ta playlist. La fin du clip tombe sur le coup.", "Arrastra esto a tu playlist. El final del clip cae en el golpe."));
    for (auto* b : { &captureButton, &playButton, &dragButton })
        addAndMakeVisible (b);

    clip.setRiseEnvelope (proc.getDisplayPeaks());
    setMoreOpen (false);
    setSize (designW, designH);
    startTimerHz (30);
}

SwellMainView::~SwellMainView()
{
    stopTimer();
}

void SwellMainView::setupKnob (Knob& k, const String& paramId, const String& name, const String& tip)
{
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 18);
    k.slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    k.slider.setColour (Slider::textBoxTextColourId, SwellColours::text);
    k.slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k.slider.setTooltip (tip);
    addAndMakeVisible (k.slider);

    k.label.setText (name, dontSendNotification);
    k.label.setJustificationType (Justification::centred);
    k.label.setFont (FontOptions (13.0f));
    k.label.setColour (Label::textColourId, SwellColours::dim);
    k.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k.slider);
    if (auto* param = proc.apvts.getParameter (paramId))
        k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void SwellMainView::setMoreOpen (bool open)
{
    moreOpen = open;
    moreButton.setToggleState (open, dontSendNotification);
    updateVisibility();
}

void SwellMainView::updateVisibility()
{
    const bool sync = syncButton.getToggleState();
    for (auto* k : mainKnobs)
    {
        k->slider.setVisible (! moreOpen);
        k->label.setVisible (! moreOpen);
    }
    length.slider.setVisible (! moreOpen && ! sync);
    division.slider.setVisible (! moreOpen && sync);

    for (auto* k : moreKnobs)
    {
        k->slider.setVisible (moreOpen);
        k->label.setVisible (moreOpen);
    }
    const bool gateOn = proc.apvts.getRawParameterValue (ParamID::gate)->load() > 0.5f;
    gateDepth.slider.setEnabled (gateOn);
    gateSmooth.slider.setEnabled (gateOn);
    gateDepth.label.setAlpha (gateOn ? 1.0f : 0.4f);
    gateSmooth.label.setAlpha (gateOn ? 1.0f : 0.4f);

    // "More" signale le gate actif même fermé
    const String moreText = (! moreOpen && gateOn) ? swell::tr ("More  ·  gate on", "Plus  ·  gate actif", "Más  ·  gate activo") : swell::tr ("More", "Plus", "Más");
    if (moreButton.getButtonText() != moreText)
        moreButton.setButtonText (moreText);
}

void SwellMainView::stepPreset (int delta)
{
    auto factory = proc.getFactoryPresetNames();
    auto user    = proc.getUserPresetNames();
    const int n  = factory.size() + user.size();
    if (n == 0) return;

    const auto current = proc.getCurrentPresetName();
    int idx = factory.indexOf (current);
    if (idx < 0 && user.contains (current))
        idx = factory.size() + user.indexOf (current);
    idx = idx < 0 ? 0 : (idx + delta + n) % n;

    if (idx < factory.size()) proc.loadFactoryPreset (idx);
    else                      proc.loadUserPreset (user[idx - factory.size()]);
}

void SwellMainView::showPresetMenu()
{
    PopupMenu m;
    m.setLookAndFeel (&lnf);
    const auto current = proc.getCurrentPresetName();
    auto factory = proc.getFactoryPresetNames();
    m.addSectionHeader (swell::tr ("Factory", "Usine", "De fábrica"));
    for (int i = 0; i < factory.size(); ++i)
        m.addItem (i + 1, factory[i], true, factory[i] == current);
    auto user = proc.getUserPresetNames();
    if (! user.isEmpty())
    {
        m.addSectionHeader (swell::tr ("My presets", "Mes presets", "Mis presets"));
        for (int i = 0; i < user.size(); ++i)
            m.addItem (1000 + i, user[i], true, user[i] == current);
    }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton).withMinimumWidth (presetButton.getWidth()),
                     [this, user] (int id)
                     {
                         if (id <= 0) return;
                         if (id < 1000) proc.loadFactoryPreset (id - 1);
                         else           proc.loadUserPreset (user[id - 1000]);
                     });
}

void SwellMainView::showMainMenu()
{
    PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addItem (1, swell::tr ("Save preset…", "Enregistrer le preset…", "Guardar preset…"));
    m.addItem (2, swell::tr ("Load a sample", "Charger un sample", "Cargar un sample"));
    m.addSeparator();
    m.addItem (3, swell::tr ("Preview with the original sound", "Écouter avec le son d'origine", "Escuchar con el sonido original"), true, proc.getPreviewWithSource());
    m.addItem (4, swell::tr ("Open clips folder", "Ouvrir le dossier des clips", "Abrir la carpeta de clips"));
    m.addItem (5, swell::tr ("Open presets folder", "Ouvrir le dossier des presets", "Abrir la carpeta de presets"));
    m.addSeparator();
    m.addItem (6, swell::tr ("How it works", "Mode d'emploi", "Cómo funciona"));
    m.addItem (7, swell::tr ("Settings", "Réglages", "Ajustes"));
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (menuButton),
                     [this] (int id)
                     {
                         switch (id)
                         {
                             case 1: savePresetDialog(); break;
                             case 2: chooseFile(); break;
                             case 3: proc.setPreviewWithSource (! proc.getPreviewWithSource()); break;
                             case 4: { auto f = SwellAudioProcessor::getRenderFolder(); f.createDirectory(); f.revealToUser(); break; }
                             case 5: { auto f = SwellAudioProcessor::getPresetFolder(); f.createDirectory(); f.revealToUser(); break; }
                             case 6: showHelp(); break;
                             case 7: showSettings(); break;
                             default: break;
                         }
                     });
}

void SwellMainView::savePresetDialog()
{
    auto* w = new AlertWindow (swell::tr ("Save preset", "Enregistrer le preset", "Guardar preset"), swell::tr ("Name", "Nom", "Nombre"), MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.getCurrentPresetName() == "Init" ? String() : proc.getCurrentPresetName());
    w->addButton (swell::tr ("Save", "Enregistrer", "Guardar"), 1, KeyPress (KeyPress::returnKey));
    w->addButton (swell::tr ("Cancel", "Annuler", "Cancelar"), 0, KeyPress (KeyPress::escapeKey));

    Component::SafePointer<SwellMainView> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result == 1 && safe != nullptr)
            safe->proc.saveUserPreset (w->getTextEditorContents ("name"));
    }), true);
}

void SwellMainView::chooseFile()
{
    chooser = std::make_unique<FileChooser> (swell::tr ("Choose a sample", "Choisis un sample", "Elige un sample"), File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f.existsAsFile())
                                  proc.renderFromFile (f);
                          });
}

void SwellMainView::showHelp()
{
    help = std::make_unique<HelpOverlay>();
    help->onClose = [this] { Component::SafePointer<SwellMainView> sp (this); MessageManager::callAsync ([sp] { if (sp) sp->help.reset(); }); };
    addAndMakeVisible (*help);
    help->setBounds (getLocalBounds());
}

void SwellMainView::showSettings()
{
    settings = std::make_unique<SettingsOverlay>();
    auto& pf = SwellSettings::file();
    settings->setCurrent (SwellColours::accent(), (float) pf.getDoubleValue ("uiScale", 1.0), pf.getBoolValue ("tooltips", true));
    settings->setInfo (swell::tr ("Latency ", "Latence ", "Latencia ") + String (roundToInt (proc.getLatencyMs())) + swell::tr (" ms  ·  rise ", " ms  ·  montée ", " ms  ·  subida ")
                       + String (proc.getLengthSeconds(), 2) + String (CharPointer_UTF8 (" s  \xc2\xb7  ")) + String (proc.getHostBpm(), 1) + " BPM");
    settings->onAccent   = [this] (Colour c) { applyAccent (c); };
    settings->onScale    = [this] (float s) { if (onScaleChange) onScaleChange (s); };
    settings->onTooltips = [this] (bool b) { if (onTooltipsChange) onTooltipsChange (b); };
    settings->onClose = [this] { Component::SafePointer<SwellMainView> sp (this); MessageManager::callAsync ([sp] { if (sp) sp->settings.reset(); }); };
    addAndMakeVisible (*settings);
    settings->setBounds (getLocalBounds());
}

void SwellMainView::applyAccent (Colour c)
{
    SwellColours::setAccent (c);
    SwellSettings::file().setValue ("accent", c.toString());
    lnf.refreshColours();
    std::function<void (Component&)> refresh = [&] (Component& comp)
    {
        comp.sendLookAndFeelChange();
        comp.repaint();
    };
    if (auto* top = getTopLevelComponent())
        refresh (*top);
    else
        refresh (*this);
}

bool SwellMainView::isInterestedInFileDrag (const StringArray& files)
{
    for (auto& f : files)
        if (File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg"))
            return true;
    return false;
}

void SwellMainView::filesDropped (const StringArray& files, int, int)
{
    clip.setHighlight (false);
    for (auto& f : files)
        if (File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg"))
        {
            proc.renderFromFile (File (f));
            break;
        }
}

void SwellMainView::timerCallback()
{
    // Outil de dev pour les captures du README :
    // SWELL_SNAPSHOT=<fichier.png> [SWELL_SNAPSHOT_SAMPLE=<son>] [SWELL_SNAPSHOT_OVERLAY=help|settings|more]
    if (! snapshotChecked)
    {
        snapshotChecked = true;
        const auto out = SystemStats::getEnvironmentVariable ("SWELL_SNAPSHOT", {});
        if (out.isNotEmpty())
        {
            const auto sample = SystemStats::getEnvironmentVariable ("SWELL_SNAPSHOT_SAMPLE", {});
            if (sample.isNotEmpty())
                proc.renderFromFile (File (sample));
            const auto overlay = SystemStats::getEnvironmentVariable ("SWELL_SNAPSHOT_OVERLAY", {});
            if (overlay == "help")     showHelp();
            if (overlay == "settings") showSettings();
            if (overlay == "more")     setMoreOpen (true);
            Timer::callAfterDelay (3000, [sp = Component::SafePointer<SwellMainView> (this), out]
            {
                if (sp == nullptr) return;
                FileOutputStream stream { File (out) };
                if (stream.openedOk())
                {
                    stream.setPosition (0);
                    stream.truncate();
                    PNGImageFormat().writeImageToStream (sp->createComponentSnapshot (sp->getLocalBounds(), true, 2.0f), stream);
                }
                if (auto* app = JUCEApplicationBase::getInstance())
                    app->systemRequestedQuit();
            });
        }
    }

    if (const int v = proc.getDisplayVersion(); v != lastDisplayVersion)
    {
        lastDisplayVersion = v;
        clip.setRiseEnvelope (proc.getDisplayPeaks());
    }

    if (const int v = proc.getRenderVersion(); v != lastRenderVersion)
    {
        lastRenderVersion = v;
        auto info = proc.getRenderInfo();
        clip.setClip (info.file, info.peaks);
        const bool ready = info.file.existsAsFile();
        if (info.busy)       clip.setStatus (swell::tr ("Rendering…", "Rendu en cours…", "Renderizando…"));
        else if (ready)      clip.setStatus (info.file.getFileNameWithoutExtension());
        else                 clip.setStatus (info.status);
        clip.setTooltip (ready ? swell::tr ("Drag the clip into your playlist. Its end lands on the hit.", "Glisse le clip dans ta playlist. Sa fin tombe sur le coup.", "Arrastra el clip a tu playlist. Su final cae en el golpe.") : String());
        playButton.setEnabled (ready);
        dragButton.setEnabled (ready);
    }

    if (proc.getCurrentPresetName() != lastPresetName)
    {
        lastPresetName = proc.getCurrentPresetName();
        presetButton.setButtonText (lastPresetName);
    }

    // Pré-écoute
    const bool playing = proc.isPreviewPlaying();
    const String playText = playing ? swell::tr ("Stop", "Stop", "Parar") : swell::tr ("Preview", "Écouter", "Escuchar");
    playButton.getProperties().set ("showStop", playing);
    if (playButton.getButtonText() != playText)
        playButton.setButtonText (playText);
    clip.setPlayhead (playing ? proc.getPreviewProgress() : -1.0f, proc.getPreviewClipFraction());

    // Capture
    ++blink;
    String capText = swell::tr ("Capture", "Capturer", "Capturar");
    bool recording = false;
    switch (proc.getCaptureState())
    {
        case SwellAudioProcessor::CaptureState::idle:      break;
        case SwellAudioProcessor::CaptureState::armed:     capText = (blink / 12) % 2 ? swell::tr ("Waiting for play…", "Attente de lecture…", "Esperando play…") : swell::tr ("Press play…", "Lance la lecture…", "Pulsa play…"); break;
        case SwellAudioProcessor::CaptureState::recording: capText = swell::tr ("Stop  ", "Stop  ", "Parar  ") + String (proc.getCaptureSeconds(), 1) + " s"; recording = true; break;
    }
    if (captureButton.getButtonText() != capText)
        captureButton.setButtonText (capText);
    captureButton.setRecording (recording);

    if (blink % 6 == 0)
        updateVisibility();   // preset chargé, automation
}

void SwellMainView::paint (Graphics& g)
{
    g.fillAll (SwellColours::bg);

    // En-tête : logo + nom, sobre
    auto header = getLocalBounds().removeFromTop (60).reduced (24, 0);
    if (logoS.isValid())
    {
        g.setOpacity (1.0f);
        g.drawImage (logoS, header.removeFromLeft (26).withSizeKeepingCentre (26, 24).toFloat(), RectanglePlacement::centred);
        header.removeFromLeft (10);
    }
    const Font title (FontOptions (19.0f, Font::bold));
    const float tw = GlyphArrangement::getStringWidth (title, "Swell");
    g.setColour (SwellColours::text);
    g.setFont (title);
    g.drawText ("Swell", header.removeFromLeft ((int) tw + 2), Justification::centredLeft);
    header.removeFromLeft (8);
    g.setColour (SwellColours::dim);
    g.setFont (FontOptions (15.0f));
    g.drawText ("Reverse Reverb", header.translated (0, 1), Justification::centredLeft);
}

void SwellMainView::resized()
{
    auto area = getLocalBounds().reduced (24, 0);

    // En-tête : ‹ preset ›  ···
    auto header = area.removeFromTop (60);
    menuButton.setBounds (header.removeFromRight (34).withSizeKeepingCentre (34, 30));
    header.removeFromRight (10);
    nextPreset.setBounds (header.removeFromRight (26).withSizeKeepingCentre (26, 30));
    presetButton.setBounds (header.removeFromRight (130).withSizeKeepingCentre (130, 30));
    prevPreset.setBounds (header.removeFromRight (26).withSizeKeepingCentre (26, 30));

    // Rooms à gauche, Sync à droite
    auto tabs = area.removeFromTop (34);
    syncButton.setBounds (tabs.removeFromRight (60).withSizeKeepingCentre (60, 24));
    character.setBounds (tabs.withSizeKeepingCentre (tabs.getWidth(), 24));
    area.removeFromTop (8);

    clip.setBounds (area.removeFromTop (196));
    area.removeFromTop (12);

    auto actions = area.removeFromTop (40);
    const int bw = (actions.getWidth() - 20) / 3;
    captureButton.setBounds (actions.removeFromLeft (bw));
    actions.removeFromLeft (10);
    playButton.setBounds (actions.removeFromLeft (bw));
    actions.removeFromLeft (10);
    dragButton.setBounds (actions);

    // Pied : More
    auto footer = area.removeFromBottom (36);
    moreButton.setBounds (footer.removeFromLeft (160).withSizeKeepingCentre (160, 24));

    // Une seule rangée de 6 boutons (principaux ou More, à la même place)
    area.removeFromTop (16);
    knobArea = area;
    auto placeRow = [this] (const std::array<Knob*, 6>& row)
    {
        auto r = knobArea;
        const int cw = r.getWidth() / 6;
        for (auto* k : row)
        {
            auto cell = r.removeFromLeft (cw);
            k->label.setBounds (cell.removeFromTop (18));
            k->slider.setBounds (cell.withSizeKeepingCentre (cw, jmin (cell.getHeight(), 92)));
        }
    };
    placeRow (mainKnobs);
    placeRow (moreKnobs);
    division.slider.setBounds (length.slider.getBounds());

    if (help != nullptr)     help->setBounds (getLocalBounds());
    if (settings != nullptr) settings->setBounds (getLocalBounds());
}

// ============================================================ Éditeur
SwellAudioProcessorEditor::SwellAudioProcessorEditor (SwellAudioProcessor& p)
    : AudioProcessorEditor (&p), view ([&]() -> SwellAudioProcessor&
      {
          // applique la couleur sauvegardée avant de construire la vue
          auto saved = SwellSettings::file().getValue ("accent");
          if (saved.isNotEmpty())
              SwellColours::setAccent (Colour::fromString (saved));
          lnf.refreshColours();
          return p;
      }(), lnf)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (view);

    view.onScaleChange    = [this] (float s) { setUIScale (s); };
    view.onTooltipsChange = [this] (bool b)
    {
        SwellSettings::file().setValue ("tooltips", b);
        setTooltipsEnabled (b);
    };
    setTooltipsEnabled (SwellSettings::file().getBoolValue ("tooltips", true));

    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) SwellMainView::designW / SwellMainView::designH);
        c->setSizeLimits (SwellMainView::designW * 3 / 4, SwellMainView::designH * 3 / 4,
                          SwellMainView::designW * 2,     SwellMainView::designH * 2);
    }
    const float s = jlimit (0.75f, 2.0f, (float) SwellSettings::file().getDoubleValue ("uiScale", 1.0));
    setSize (roundToInt (SwellMainView::designW * s), roundToInt (SwellMainView::designH * s));
}

SwellAudioProcessorEditor::~SwellAudioProcessorEditor()
{
    tooltipWindow.reset();
    setLookAndFeel (nullptr);
}

void SwellAudioProcessorEditor::setTooltipsEnabled (bool b)
{
    if (b && tooltipWindow == nullptr)
    {
        tooltipWindow = std::make_unique<TooltipWindow> (this, 800);
        tooltipWindow->setLookAndFeel (&lnf);
    }
    else if (! b)
    {
        tooltipWindow.reset();
    }
}

void SwellAudioProcessorEditor::setUIScale (float s)
{
    setSize (roundToInt (SwellMainView::designW * s), roundToInt (SwellMainView::designH * s));
}

void SwellAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) SwellMainView::designW;
    view.setBounds (0, 0, SwellMainView::designW, SwellMainView::designH);
    view.setTransform (AffineTransform::scale (s));
    SwellSettings::file().setValue ("uiScale", s);
}

#include "ui/WelcomeHubComponent.h"

#include <algorithm>
#include <cmath>

#include "ui/Icons.h"
#include "ui/Theme.h"

namespace lynx
{
namespace
{
juce::String relativeTimeText (juce::Time t)
{
    if (t == juce::Time())
        return {};
    const auto diff = juce::Time::getCurrentTime() - t;
    const auto mins = (int) diff.inMinutes();
    if (mins < 1)
        return "Just now";
    if (mins < 60)
        return juce::String (mins) + (mins == 1 ? " min ago" : " mins ago");
    const auto hours = (int) diff.inHours();
    if (hours < 24)
        return juce::String (hours) + (hours == 1 ? " hour ago" : " hours ago");
    const auto days = (int) diff.inDays();
    if (days < 30)
        return juce::String (days) + (days == 1 ? " day ago" : " days ago");
    return t.formatted ("%d %b %Y");
}

void drawCameraIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    const auto cx = r.getCentreX();
    const auto cy = r.getCentreY() + 0.5f;
    juce::Path p;
    p.addRoundedRectangle (cx - 6.0f, cy - 4.0f, 12.0f, 8.5f, 1.8f);
    p.startNewSubPath (cx - 3.0f, cy - 4.0f);
    p.lineTo (cx - 2.0f, cy - 6.0f);
    p.lineTo (cx + 2.0f, cy - 6.0f);
    p.lineTo (cx + 3.0f, cy - 4.0f);
    g.strokePath (p, juce::PathStrokeType (1.25f));
    g.drawEllipse (cx - 2.2f, cy - 1.9f, 4.4f, 4.4f, 1.25f);
}

void drawTrashIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    const auto cx = r.getCentreX();
    const auto cy = r.getCentreY();
    juce::Path p;
    p.startNewSubPath (cx - 4.5f, cy - 3.5f);
    p.lineTo (cx + 4.5f, cy - 3.5f);
    p.startNewSubPath (cx - 2.0f, cy - 3.5f);
    p.lineTo (cx - 1.5f, cy - 5.2f);
    p.lineTo (cx + 1.5f, cy - 5.2f);
    p.lineTo (cx + 2.0f, cy - 3.5f);
    p.startNewSubPath (cx - 3.3f, cy - 3.5f);
    p.lineTo (cx - 2.6f, cy + 4.8f);
    p.lineTo (cx + 2.6f, cy + 4.8f);
    p.lineTo (cx + 3.3f, cy - 3.5f);
    g.strokePath (p, juce::PathStrokeType (1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawProjectCard (juce::Graphics& g,
                      const juce::File& file,
                      const juce::Image& cover,
                      const juce::String& subtitle,
                      juce::Rectangle<int> cardBounds,
                      juce::Rectangle<int> coverBtnBounds,
                      juce::Rectangle<int> trashBtnBounds,
                      bool isHov,
                      int hoveredSubBtn,
                      bool compactText)
{
    const auto b = cardBounds.toFloat();
    const int footerH = compactText ? 44 : 52;

    g.setColour (isHov ? juce::Colour (0xff1c1f26) : juce::Colour (0xff15171c));
    g.fillRoundedRectangle (b, 10.0f);
    g.setColour (isHov ? juce::Colour (0xff2dd4bf).withAlpha (0.55f) : juce::Colour (0xff262932));
    g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);

    const auto thumb = cardBounds.withHeight (cardBounds.getHeight() - footerH).reduced (1);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (thumb.toFloat(), 9.0f);
        g.reduceClipRegion (clip);

        g.setColour (juce::Colour (0xff0e1014));
        g.fillRect (thumb);

        if (cover.isValid())
        {
            g.drawImage (cover, thumb.toFloat(),
                         juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }
        else
        {
            g.setColour (juce::Colour (0xff1b1e26));
            for (int gx = thumb.getX() + 18; gx < thumb.getRight(); gx += 18)
                g.drawVerticalLine (gx, (float) thumb.getY(), (float) thumb.getBottom());
            for (int gy = thumb.getY() + 18; gy < thumb.getBottom(); gy += 18)
                g.drawHorizontalLine (gy, (float) thumb.getX(), (float) thumb.getRight());

            icons::draw (g, Icon::pattern, thumb.toFloat().withSizeKeepingCentre (24.0f, 24.0f),
                         juce::Colour (0xff4b5563));
        }

        juce::ColourGradient grad (juce::Colours::transparentBlack, 0.0f, (float) thumb.getBottom() - 22.0f,
                                   juce::Colour (0xff15171c).withAlpha (0.85f), 0.0f, (float) thumb.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (thumb.withTop (thumb.getBottom() - 22));
    }

    const auto drawOverlayBtn = [&] (juce::Rectangle<int> r, bool active, juce::Colour activeBg) {
        g.setColour (active ? activeBg : juce::Colour (0xcc111318));
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (juce::Colours::white.withAlpha (active ? 0.35f : 0.12f));
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
    };

    const bool coverActive = isHov && hoveredSubBtn == 1;
    const bool trashActive = isHov && hoveredSubBtn == 2;
    drawOverlayBtn (coverBtnBounds, coverActive, juce::Colour (0xff2563eb));
    drawCameraIcon (g, coverBtnBounds.toFloat(), coverActive ? juce::Colours::white : juce::Colour (0xffcbd5e1));

    drawOverlayBtn (trashBtnBounds, trashActive, juce::Colour (0xffdc2626));
    drawTrashIcon (g, trashBtnBounds.toFloat(), trashActive ? juce::Colours::white : juce::Colour (0xffcbd5e1));

    const auto textArea = cardBounds.withTop (thumb.getBottom()).reduced (11, compactText ? 4 : 6);
    g.setColour (juce::Colour (0xfff3f4f6));
    g.setFont (theme::font (compactText ? 12.5f : 13.5f, true));
    g.drawFittedText (file.getFileNameWithoutExtension(), textArea.withHeight (compactText ? 17 : 20),
                      juce::Justification::centredLeft, 1);

    g.setColour (juce::Colour (0xff7c8594));
    g.setFont (theme::font (compactText ? 10.5f : 11.5f));
    g.drawFittedText (subtitle, textArea.withTrimmedTop (compactText ? 18 : 21).withHeight (16),
                      juce::Justification::centredLeft, 1);
}
} // namespace

class WelcomeHubComponent::GridContent final : public juce::Component
{
public:
    struct Entry
    {
        juce::File file;
        juce::Image cover;
        juce::String subtitle;
        juce::Rectangle<int> cardBounds;
        juce::Rectangle<int> coverBtnBounds;
        juce::Rectangle<int> trashBtnBounds;
    };

    explicit GridContent (WelcomeHubComponent& ownerIn) : owner (ownerIn)
    {
        setInterceptsMouseClicks (true, false);
    }

    std::vector<Entry> entries;
    int hoveredCard = -1;
    int hoveredSubBtn = 0;

    void layoutCards (int width)
    {
        const int gap = 14;
        const int cols = width >= 680 ? 4 : juce::jmax (1, (width + gap) / (190 + gap));
        const int cardW = (width - gap * (cols - 1)) / cols;
        const int thumbH = juce::roundToInt (cardW * 0.56f);
        const int cardH = thumbH + 52;

        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const int col = i % cols;
            const int row = i / cols;
            const auto b = juce::Rectangle<int> (col * (cardW + gap), row * (cardH + gap), cardW, cardH);
            entries[(std::size_t) i].cardBounds = b;
            entries[(std::size_t) i].trashBtnBounds = { b.getRight() - 30, b.getY() + 7, 23, 23 };
            entries[(std::size_t) i].coverBtnBounds = { b.getRight() - 57, b.getY() + 7, 23, 23 };
        }

        const int rows = entries.empty() ? 1 : ((int) entries.size() + cols - 1) / cols;
        setSize (width, juce::jmax (220, rows * (cardH + gap)));
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        if (entries.empty())
        {
            g.setColour (juce::Colour (0xff6b7280));
            g.setFont (theme::font (14.0f));
            g.drawText ("No projects found. Click \"New project\" to start creating.", getLocalBounds().withHeight (160),
                        juce::Justification::centred, true);
            return;
        }

        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const auto& e = entries[(std::size_t) i];
            drawProjectCard (g, e.file, e.cover, e.subtitle,
                             e.cardBounds, e.coverBtnBounds, e.trashBtnBounds,
                             hoveredCard == i, hoveredSubBtn, false);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        int card = -1;
        int sub = 0;
        for (int i = 0; i < (int) entries.size(); ++i)
        {
            if (entries[(std::size_t) i].cardBounds.contains (e.getPosition()))
            {
                card = i;
                if (entries[(std::size_t) i].coverBtnBounds.contains (e.getPosition()))
                    sub = 1;
                else if (entries[(std::size_t) i].trashBtnBounds.contains (e.getPosition()))
                    sub = 2;
                break;
            }
        }
        if (card != hoveredCard || sub != hoveredSubBtn)
        {
            hoveredCard = card;
            hoveredSubBtn = sub;
            setMouseCursor (card >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        if (hoveredCard != -1)
        {
            hoveredCard = -1;
            hoveredSubBtn = 0;
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const auto& entry = entries[(std::size_t) i];
            if (! entry.cardBounds.contains (e.getPosition()))
                continue;

            const auto targetFile = entry.file;
            if (entry.coverBtnBounds.contains (e.getPosition()))
            {
                owner.chooseCoverFor (targetFile);
                return;
            }
            if (entry.trashBtnBounds.contains (e.getPosition()))
            {
                if (owner.callbacks.onTrashRecent)
                    owner.callbacks.onTrashRecent (targetFile);
                owner.refreshProjects();
                return;
            }
            if (owner.callbacks.onOpenRecent)
                owner.callbacks.onOpenRecent (targetFile);
            return;
        }
    }

    int cardIndexAt (juce::Point<int> p) const
    {
        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(std::size_t) i].cardBounds.contains (p))
                return i;
        return -1;
    }

private:
    WelcomeHubComponent& owner;
};

WelcomeHubComponent::WelcomeHubComponent (Callbacks callbacksIn)
    : callbacks (std::move (callbacksIn))
{
    setOpaque (true);
    setInterceptsMouseClicks (true, true);

    loadProfile();

    searchBox.setTextToShowWhenEmpty ("Search projects...", juce::Colour (0xff6b7280));
    searchBox.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff16181e));
    searchBox.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff991b1b));
    searchBox.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xfff12c18));
    searchBox.setColour (juce::TextEditor::textColourId, juce::Colour (0xfff3f4f6));
    searchBox.setFont (theme::font (13.0f));
    searchBox.setBorder (juce::BorderSize<int> (6, 12, 6, 12));
    searchBox.onTextChange = [this] { refreshProjects(); };
    addAndMakeVisible (searchBox);

    nameEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1a1d24));
    nameEditor.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xfff12c18));
    nameEditor.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    nameEditor.setJustification (juce::Justification::centred);
    nameEditor.setFont (theme::font (24.0f, true));
    nameEditor.onReturnKey = [this] { finishEditName (true); };
    nameEditor.onEscapeKey = [this] { finishEditName (false); };
    nameEditor.onFocusLost = [this] { finishEditName (true); };
    addChildComponent (nameEditor);

    gridContent = std::make_unique<GridContent> (*this);
    viewport.setViewedComponent (gridContent.get(), false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    refreshProjects();
}

WelcomeHubComponent::~WelcomeHubComponent() = default;

void WelcomeHubComponent::loadProfile()
{
    const auto nameFile = callbacks.settingsFolder.getChildFile ("profile_name.txt");
    if (nameFile.existsAsFile())
    {
        const auto loaded = nameFile.loadFileAsString().trim();
        if (loaded.isNotEmpty())
            profileName = loaded;
    }

    const auto avatarFile = callbacks.settingsFolder.getChildFile ("profile_avatar.png");
    if (avatarFile.existsAsFile())
        profileAvatar = juce::ImageFileFormat::loadFrom (avatarFile);
}

void WelcomeHubComponent::saveProfileName (const juce::String& newName)
{
    const auto clean = newName.trim();
    if (clean.isEmpty())
        return;
    profileName = clean;
    callbacks.settingsFolder.createDirectory();
    callbacks.settingsFolder.getChildFile ("profile_name.txt").replaceWithText (profileName);
    repaint();
}

void WelcomeHubComponent::beginEditName()
{
    nameEditor.setText (profileName, false);
    nameEditor.setBounds (nameBounds.expanded (10, 2));
    nameEditor.setVisible (true);
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
}

void WelcomeHubComponent::finishEditName (bool commit)
{
    if (! nameEditor.isVisible())
        return;
    const auto text = nameEditor.getText();
    nameEditor.setVisible (false);
    if (commit)
        saveProfileName (text);
    repaint();
}

void WelcomeHubComponent::saveProfileAvatar (const juce::File& imageFile)
{
    auto img = juce::ImageFileFormat::loadFrom (imageFile);
    if (! img.isValid())
        return;

    const int size = 320;
    juce::Image scaled (juce::Image::ARGB, size, size, true);
    {
        juce::Graphics g (scaled);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (img, juce::Rectangle<float> (0.0f, 0.0f, (float) size, (float) size),
                     juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
    }

    callbacks.settingsFolder.createDirectory();
    const auto out = callbacks.settingsFolder.getChildFile ("profile_avatar.png");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (stream.openedOk())
    {
        juce::PNGImageFormat png;
        png.writeImageToStream (scaled, stream);
    }
    profileAvatar = scaled;
    repaint();
}

void WelcomeHubComponent::chooseProfileAvatar()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose profile picture",
                                                       juce::File::getSpecialLocation (juce::File::userPicturesDirectory),
                                                       "*.png;*.jpg;*.jpeg;*.webp;*.bmp");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& chooser) {
                                  const auto imgFile = chooser.getResult();
                                  if (imgFile.existsAsFile())
                                      saveProfileAvatar (imgFile);
                              });
}

juce::File WelcomeHubComponent::coverFileFor (const juce::File& projectFile) const
{
    const auto hash = juce::String::toHexString (projectFile.getFullPathName().hashCode64());
    return callbacks.settingsFolder.getChildFile ("covers").getChildFile (hash + ".png");
}

void WelcomeHubComponent::saveCoverImage (const juce::File& projectFile, const juce::File& imageFile)
{
    auto img = juce::ImageFileFormat::loadFrom (imageFile);
    if (! img.isValid())
        return;

    const int maxDim = 640;
    const auto scale = juce::jmin (1.0f, (float) maxDim / (float) juce::jmax (img.getWidth(), img.getHeight()));
    const int targetW = juce::jmax (1, juce::roundToInt (img.getWidth() * scale));
    const int targetH = juce::jmax (1, juce::roundToInt (img.getHeight() * scale));
    juce::Image scaled (juce::Image::RGB, targetW, targetH, true);
    {
        juce::Graphics g (scaled);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (img, 0.0f, 0.0f, (float) targetW, (float) targetH,
                     0.0f, 0.0f, (float) img.getWidth(), (float) img.getHeight());
    }

    const auto out = coverFileFor (projectFile);
    out.getParentDirectory().createDirectory();
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (stream.openedOk())
    {
        juce::PNGImageFormat png;
        png.writeImageToStream (scaled, stream);
    }
}

void WelcomeHubComponent::chooseCoverFor (const juce::File& projectFile)
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose project cover image",
                                                       juce::File::getSpecialLocation (juce::File::userPicturesDirectory),
                                                       "*.png;*.jpg;*.jpeg;*.webp;*.bmp");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, projectFile] (const juce::FileChooser& chooser) {
                                  const auto imgFile = chooser.getResult();
                                  if (imgFile.existsAsFile())
                                  {
                                      saveCoverImage (projectFile, imgFile);
                                      refreshProjects();
                                  }
                              });
}

void WelcomeHubComponent::refreshProjects()
{
    if (gridContent == nullptr)
        return;

    gridContent->entries.clear();
    sideEntries.clear();
    const auto query = searchBox.getText().trim().toLowerCase();

    if (callbacks.getRecentList)
    {
        auto& list = callbacks.getRecentList();
        for (int i = 0; i < list.getNumFiles(); ++i)
        {
            const auto f = list.getFile (i);
            if (! f.existsAsFile())
                continue;

            const auto cover = coverFileFor (f);
            juce::Image coverImg;
            if (cover.existsAsFile())
                coverImg = juce::ImageFileFormat::loadFrom (cover);

            const auto ago = relativeTimeText (f.getLastModificationTime());
            const auto folder = f.getParentDirectory().getFileName();
            const auto sub = ago.isNotEmpty() ? (ago + "  ·  " + folder) : folder;

            if ((int) sideEntries.size() < 2)
            {
                SideEntry se;
                se.file = f;
                se.cover = coverImg;
                se.subtitle = sub;
                sideEntries.push_back (std::move (se));
            }

            if (query.isNotEmpty() && ! f.getFileNameWithoutExtension().toLowerCase().contains (query))
                continue;

            GridContent::Entry entry;
            entry.file = f;
            entry.cover = coverImg;
            entry.subtitle = sub;
            gridContent->entries.push_back (std::move (entry));
        }
    }

    if (sortByName)
    {
        std::sort (gridContent->entries.begin(), gridContent->entries.end(),
                   [] (const GridContent::Entry& a, const GridContent::Entry& b) {
                       return a.file.getFileNameWithoutExtension().compareNatural (b.file.getFileNameWithoutExtension()) < 0;
                   });
    }

    resized();
    repaint();
}

void WelcomeHubComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0f1014));

    const int leftMargin = juce::jmax (36, getWidth() / 11);

    // Main title ("Lynx Share")
    g.setFont (theme::font (36.0f, true));
    g.setColour (juce::Colours::white);
    g.drawText ("BandLab", leftMargin, 34, 340, 44, juce::Justification::centredLeft, false);

    // Action Cards
    const auto drawActionCard = [&] (juce::Rectangle<int> r, bool primary, bool hovered,
                                     const juce::String& title, const juce::String& sub, Icon icon) {
        const auto rf = r.toFloat();
        if (primary)
        {
            g.setColour (hovered ? juce::Colour (0xffff4733) : juce::Colour (0xfff12c18));
            g.fillRoundedRectangle (rf, 12.0f);
        }
        else
        {
            g.setColour (hovered ? juce::Colour (0xff1c1f27) : juce::Colour (0xff16181f));
            g.fillRoundedRectangle (rf, 12.0f);
            g.setColour (hovered ? juce::Colour (0xff3a3f4d) : juce::Colour (0xff262934));
            g.drawRoundedRectangle (rf.reduced (0.5f), 12.0f, 1.0f);
        }

        const auto circle = juce::Rectangle<float> (rf.getX() + 18.0f, rf.getCentreY() - 17.0f, 34.0f, 34.0f);
        g.setColour (primary ? juce::Colours::black.withAlpha (0.14f) : juce::Colour (0xff222631));
        g.fillEllipse (circle);
        icons::draw (g, icon, circle.withSizeKeepingCentre (15.0f, 15.0f),
                     primary ? juce::Colour (0xffffffff) : juce::Colour (0xffe5e7eb));

        const auto textX = (int) circle.getRight() + 14;
        const auto textW = r.getRight() - textX - 14;
        g.setFont (theme::font (14.5f, true));
        g.setColour (primary ? juce::Colour (0xffffffff) : juce::Colour (0xfff3f4f6));
        g.drawFittedText (title, textX, r.getY() + 15, textW, 20, juce::Justification::centredLeft, 1);

        g.setFont (theme::font (11.5f));
        g.setColour (primary ? juce::Colour (0xffffd6d1) : juce::Colour (0xff8b949e));
        g.drawFittedText (sub, textX, r.getY() + 36, textW, 18, juce::Justification::centredLeft, 1);
    };

    drawActionCard (newCardBounds, true, hoveredAction == 0, "New project", "Start with an empty rack", Icon::plus);
    drawActionCard (openCardBounds, false, hoveredAction == 1, "Open project", "Browse .lynx projects on disk", Icon::folder);
    drawActionCard (importCardBounds, false, hoveredAction == 2, "Import FL Studio / ZIP", "Open .flp or zipped loop package", Icon::project);

    // Recent Projects Section Header
    const int secY = importCardBounds.getBottom() + 26;
    g.setFont (theme::font (15.5f, true));
    g.setColour (juce::Colour (0xfff3f4f6));
    g.drawText ("Recent projects", leftMargin, secY, 140, 28, juce::Justification::centredLeft, false);

    // Count pill
    const int count = gridContent != nullptr ? (int) gridContent->entries.size() : 0;
    const auto pill = juce::Rectangle<float> ((float) (leftMargin + 132), (float) (secY + 4), 28.0f, 20.0f);
    g.setColour (juce::Colour (0xff1d2028));
    g.fillRoundedRectangle (pill, 10.0f);
    g.setFont (theme::font (11.5f, true));
    g.setColour (juce::Colour (0xff9ca3af));
    g.drawText (juce::String (count), pill.toNearestInt(), juce::Justification::centred, false);

    // Sort pill (Recent | Name)
    const auto sortShell = sortRecentBounds.getUnion (sortNameBounds).expanded (2, 2).toFloat();
    g.setColour (juce::Colour (0xff16181f));
    g.fillRoundedRectangle (sortShell, 8.0f);
    g.setColour (juce::Colour (0xff262934));
    g.drawRoundedRectangle (sortShell.reduced (0.5f), 8.0f, 1.0f);

    const auto drawSortBtn = [&] (juce::Rectangle<int> r, bool active, const juce::String& label) {
        if (active)
        {
            g.setColour (juce::Colour (0xff1f3a2e));
            g.fillRoundedRectangle (r.toFloat(), 6.0f);
        }
        g.setFont (theme::font (12.0f, active));
        g.setColour (active ? juce::Colour (0xff34d399) : juce::Colour (0xff8b949e));
        g.drawText (label, r, juce::Justification::centred, false);
    };
    drawSortBtn (sortRecentBounds, ! sortByName, "Recent");
    drawSortBtn (sortNameBounds, sortByName, "Name");

    // --- Right Sidebar: Circular Profile Avatar + Name + Quick Recent Projects ---
    if (! avatarBounds.isEmpty())
    {
        const auto af = avatarBounds.toFloat();
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path circleClip;
            circleClip.addEllipse (af);
            g.reduceClipRegion (circleClip);

            if (profileAvatar.isValid())
            {
                g.drawImage (profileAvatar, af,
                             juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
            }
            else
            {
                g.setColour (juce::Colour (0xff1a1d26));
                g.fillEllipse (af);
                icons::draw (g, Icon::note, af.withSizeKeepingCentre (44.0f, 44.0f), juce::Colour (0xff6b7280));
            }

            if (hoveredAction == 5)
            {
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillEllipse (af);
                g.setColour (juce::Colours::white);
                g.setFont (theme::font (12.5f, true));
                g.drawText ("Change photo", avatarBounds, juce::Justification::centred, false);
            }
        }

        g.setColour (hoveredAction == 5 ? juce::Colour (0xfff12c18) : juce::Colour (0xff2b303d));
        g.drawEllipse (af.reduced (0.5f), 1.5f);

        // Profile Name ("lunaaa")
        if (! nameEditor.isVisible())
        {
            g.setFont (theme::font (26.0f, true));
            g.setColour (hoveredAction == 6 ? juce::Colour (0xfff12c18) : juce::Colours::white);
            g.drawFittedText (profileName, nameBounds, juce::Justification::centred, 1);
        }

        // Right Sidebar "recent projects" header
        g.setFont (theme::font (17.0f));
        g.setColour (juce::Colour (0xff9ca3af));
        g.drawText ("recent projects", sideHeaderBounds, juce::Justification::centredLeft, false);

        for (int i = 0; i < (int) sideEntries.size(); ++i)
        {
            const auto& se = sideEntries[(std::size_t) i];
            drawProjectCard (g, se.file, se.cover, se.subtitle,
                             se.cardBounds, se.coverBtnBounds, se.trashBtnBounds,
                             hoveredSideCard == i, hoveredSideSubBtn, true);
        }
    }
}

void WelcomeHubComponent::resized()
{
    const int w = getWidth();
    const int leftMargin = juce::jmax (36, w / 11);
    const int rightMargin = juce::jmax (28, w / 28);
    const int sidebarW = w >= 980 ? juce::jlimit (210, 260, w / 5) : 0;
    const int sidebarGap = sidebarW > 0 ? juce::jmax (28, w / 24) : 0;

    const int mainW = juce::jmax (320, w - leftMargin - rightMargin - sidebarW - sidebarGap);

    // 2-column action grid on left
    const int cardsY = 92;
    const int gap = 14;
    const int actionW = (mainW - gap) / 2;
    const int actionH = 68;

    newCardBounds = { leftMargin, cardsY, actionW, actionH };
    openCardBounds = { leftMargin + actionW + gap, cardsY, actionW, actionH };
    importCardBounds = { leftMargin, cardsY + actionH + 12, actionW, actionH };

    const int secY = importCardBounds.getBottom() + 26;
    sortNameBounds = { leftMargin + mainW - 68, secY + 2, 66, 26 };
    sortRecentBounds = { sortNameBounds.getX() - 70, secY + 2, 68, 26 };

    const int searchW = juce::jmin (320, juce::jmax (140, sortRecentBounds.getX() - (leftMargin + 185)));
    searchBox.setBounds (sortRecentBounds.getX() - searchW - 14, secY, searchW, 30);

    const int gridTop = secY + 42;
    viewport.setBounds (leftMargin, gridTop, mainW, juce::jmax (120, getHeight() - gridTop - 20));
    if (gridContent != nullptr)
        gridContent->layoutCards (juce::jmax (220, viewport.getWidth() - 10));

    // Right sidebar layout
    if (sidebarW > 0)
    {
        const int sideX = leftMargin + mainW + sidebarGap;
        const int avatarSize = juce::jmin (164, sidebarW - 24);
        avatarBounds = { sideX + (sidebarW - avatarSize) / 2, 38, avatarSize, avatarSize };
        nameBounds = { sideX, avatarBounds.getBottom() + 14, sidebarW, 34 };
        if (nameEditor.isVisible())
            nameEditor.setBounds (nameBounds.expanded (10, 2));

        sideHeaderBounds = { sideX, nameBounds.getBottom() + 24, sidebarW, 26 };
        int cardY = sideHeaderBounds.getBottom() + 10;
        const int sideThumbH = juce::roundToInt (sidebarW * 0.56f);
        const int sideCardH = sideThumbH + 44;

        for (int i = 0; i < (int) sideEntries.size(); ++i)
        {
            const auto b = juce::Rectangle<int> (sideX, cardY, sidebarW, sideCardH);
            sideEntries[(std::size_t) i].cardBounds = b;
            sideEntries[(std::size_t) i].trashBtnBounds = { b.getRight() - 28, b.getY() + 6, 22, 22 };
            sideEntries[(std::size_t) i].coverBtnBounds = { b.getRight() - 53, b.getY() + 6, 22, 22 };
            cardY += sideCardH + 14;
        }
    }
    else
    {
        avatarBounds = {};
        nameBounds = {};
        sideHeaderBounds = {};
    }
}

void WelcomeHubComponent::mouseMove (const juce::MouseEvent& e)
{
    int hit = -1;
    const auto p = e.getPosition();
    if (newCardBounds.contains (p)) hit = 0;
    else if (openCardBounds.contains (p)) hit = 1;
    else if (importCardBounds.contains (p)) hit = 2;
    else if (sortRecentBounds.contains (p)) hit = 3;
    else if (sortNameBounds.contains (p)) hit = 4;
    else if (avatarBounds.contains (p)) hit = 5;
    else if (nameBounds.contains (p)) hit = 6;

    int sideCard = -1;
    int sideSub = 0;
    if (hit == -1)
    {
        for (int i = 0; i < (int) sideEntries.size(); ++i)
        {
            if (sideEntries[(std::size_t) i].cardBounds.contains (p))
            {
                sideCard = i;
                if (sideEntries[(std::size_t) i].coverBtnBounds.contains (p))
                    sideSub = 1;
                else if (sideEntries[(std::size_t) i].trashBtnBounds.contains (p))
                    sideSub = 2;
                break;
            }
        }
    }

    if (hit != hoveredAction || sideCard != hoveredSideCard || sideSub != hoveredSideSubBtn)
    {
        hoveredAction = hit;
        hoveredSideCard = sideCard;
        hoveredSideSubBtn = sideSub;
        const bool hand = (hit >= 0 || sideCard >= 0);
        setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void WelcomeHubComponent::mouseExit (const juce::MouseEvent&)
{
    if (hoveredAction != -1 || hoveredSideCard != -1)
    {
        hoveredAction = -1;
        hoveredSideCard = -1;
        hoveredSideSubBtn = 0;
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void WelcomeHubComponent::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (newCardBounds.contains (p) && callbacks.onNewProject)
    {
        callbacks.onNewProject();
        return;
    }
    if (openCardBounds.contains (p) && callbacks.onOpenProject)
    {
        callbacks.onOpenProject();
        return;
    }
    if (importCardBounds.contains (p) && callbacks.onImportFlp)
    {
        callbacks.onImportFlp();
        return;
    }
    if (sortRecentBounds.contains (p) && sortByName)
    {
        sortByName = false;
        refreshProjects();
        return;
    }
    if (sortNameBounds.contains (p) && ! sortByName)
    {
        sortByName = true;
        refreshProjects();
        return;
    }
    if (avatarBounds.contains (p))
    {
        chooseProfileAvatar();
        return;
    }
    if (nameBounds.contains (p))
    {
        beginEditName();
        return;
    }

    for (int i = 0; i < (int) sideEntries.size(); ++i)
    {
        const auto& se = sideEntries[(std::size_t) i];
        if (! se.cardBounds.contains (p))
            continue;

        const auto targetFile = se.file;
        if (se.coverBtnBounds.contains (p))
        {
            chooseCoverFor (targetFile);
            return;
        }
        if (se.trashBtnBounds.contains (p))
        {
            if (callbacks.onTrashRecent)
                callbacks.onTrashRecent (targetFile);
            refreshProjects();
            return;
        }
        if (callbacks.onOpenRecent)
            callbacks.onOpenRecent (targetFile);
        return;
    }
}

bool WelcomeHubComponent::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        const juce::File file (f);
        if (file.hasFileExtension ("lynx;flp;zip;lynxpack;png;jpg;jpeg;webp;bmp"))
            return true;
    }
    return false;
}

void WelcomeHubComponent::filesDropped (const juce::StringArray& files, int x, int y)
{
    if (files.isEmpty())
        return;

    const juce::File dropped (files[0]);
    const juce::Point<int> pt (x, y);

    if (dropped.hasFileExtension ("png;jpg;jpeg;webp;bmp"))
    {
        if (avatarBounds.contains (pt))
        {
            saveProfileAvatar (dropped);
            return;
        }

        for (const auto& se : sideEntries)
        {
            if (se.cardBounds.contains (pt))
            {
                saveCoverImage (se.file, dropped);
                refreshProjects();
                return;
            }
        }

        if (gridContent != nullptr)
        {
            const auto localInGrid = gridContent->getLocalPoint (this, pt);
            const int idx = gridContent->cardIndexAt (localInGrid);
            if (idx >= 0 && idx < (int) gridContent->entries.size())
            {
                saveCoverImage (gridContent->entries[(std::size_t) idx].file, dropped);
                refreshProjects();
            }
        }
        return;
    }

    if (dropped.hasFileExtension ("lynx;flp;zip;lynxpack") && callbacks.onOpenRecent)
        callbacks.onOpenRecent (dropped);
}
} // namespace lynx

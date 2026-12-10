#pragma once

#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace lynx
{
class WelcomeHubComponent final : public juce::Component,
                                  public juce::FileDragAndDropTarget
{
public:
    struct Callbacks
    {
        std::function<void()> onNewProject;
        std::function<void()> onOpenProject;
        std::function<void()> onImportFlp;
        std::function<void (const juce::File&)> onOpenRecent;
        std::function<void (const juce::File&)> onTrashRecent;
        std::function<juce::RecentlyOpenedFilesList&()> getRecentList;
        juce::File settingsFolder;
    };

    explicit WelcomeHubComponent (Callbacks callbacksIn);
    ~WelcomeHubComponent() override;

    void refreshProjects();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    class GridContent;

    struct SideEntry
    {
        juce::File file;
        juce::Image cover;
        juce::String subtitle;
        juce::Rectangle<int> cardBounds;
        juce::Rectangle<int> coverBtnBounds;
        juce::Rectangle<int> trashBtnBounds;
    };

    Callbacks callbacks;
    juce::TextEditor searchBox;
    juce::TextEditor nameEditor;
    std::unique_ptr<GridContent> gridContent;
    juce::Viewport viewport;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Image profileAvatar;
    juce::String profileName { "lunaaa" };
    std::vector<SideEntry> sideEntries;

    bool sortByName = false;
    // 0 = new, 1 = open, 2 = import, 3 = sortRecent, 4 = sortName, 5 = avatar, 6 = name
    int hoveredAction = -1;
    int hoveredSideCard = -1;
    int hoveredSideSubBtn = 0; // 0 = card, 1 = cover, 2 = trash

    juce::Rectangle<int> newCardBounds;
    juce::Rectangle<int> openCardBounds;
    juce::Rectangle<int> importCardBounds;
    juce::Rectangle<int> sortRecentBounds;
    juce::Rectangle<int> sortNameBounds;
    juce::Rectangle<int> avatarBounds;
    juce::Rectangle<int> nameBounds;
    juce::Rectangle<int> sideHeaderBounds;

    void loadProfile();
    void saveProfileName (const juce::String& newName);
    void beginEditName();
    void finishEditName (bool commit);
    void chooseProfileAvatar();
    void saveProfileAvatar (const juce::File& imageFile);

    void chooseCoverFor (const juce::File& projectFile);
    juce::File coverFileFor (const juce::File& projectFile) const;
    void saveCoverImage (const juce::File& projectFile, const juce::File& imageFile);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WelcomeHubComponent)
};
} // namespace lynx

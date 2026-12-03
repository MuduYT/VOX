#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../ApexProcessor.h"
#include <functional>
#include <vector>

namespace apexgui
{

// Full-canvas preset browser. It is an editor-only overlay; it does not add
// automatable parameters and never touches DSP state until Load is pressed.
class PresetBrowserComponent final : public juce::Component,
                                    private juce::ListBoxModel
{
public:
    PresetBrowserComponent(ApexVocalSuiteProcessor& processor,
                           std::function<void(int)> onLoad,
                           std::function<void(const juce::File&)> onLoadUserPreset,
                           std::function<void()> onSaveUserPreset,
                           std::function<void()> onImportUserPreset,
                           std::function<void()> onClose)
        : proc(processor), loadPreset(std::move(onLoad)),
          loadUserPreset(std::move(onLoadUserPreset)),
          saveUserPreset(std::move(onSaveUserPreset)),
          importUserPreset(std::move(onImportUserPreset)),
          closeBrowser(std::move(onClose)),
          presetList("APEX preset catalog", this)
    {
        setOpaque(true);

        categoryBox.addItem("ALL STYLES", 1);
        const auto categories = ApexVocalSuiteProcessor::getPresetCategories();
        for (int i = 0; i < categories.size(); ++i)
            categoryBox.addItem(categories[i].toUpperCase(), i + 2);
        categoryBox.addItem("USER PRESETS", categories.size() + 2);
        categoryBox.setSelectedId(1, juce::dontSendNotification);
        categoryBox.onChange = [this] { refreshList(); };
        addAndMakeVisible(categoryBox);

        roleBox.addItem("ALL ROLES", 1);
        roleBox.addItem("LEAD", 2);
        roleBox.addItem("AD-LIB", 3);
        roleBox.addItem("DOUBLE", 4);
        roleBox.addItem("FULL CHAIN", 5);
        roleBox.setSelectedId(1, juce::dontSendNotification);
        roleBox.onChange = [this] { refreshList(); };
        addAndMakeVisible(roleBox);

        searchBox.setTextToShowWhenEmpty("Search genre, artist reference, sound or use...", juce::Colour(0xff8793a6));
        searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff111722));
        searchBox.setColour(juce::TextEditor::textColourId, juce::Colour(0xffedf2fa));
        searchBox.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff384252));
        searchBox.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xfff0c45b));
        searchBox.onTextChange = [this] { refreshList(); };
        addAndMakeVisible(searchBox);

        favoritesOnly.setButtonText("FAVORITES");
        favoritesOnly.setColour(juce::ToggleButton::textColourId, juce::Colour(0xfff2d47a));
        favoritesOnly.setTooltip("Show only presets you marked with the star");
        favoritesOnly.onClick = [this] { refreshList(); };
        addAndMakeVisible(favoritesOnly);

        presetList.setRowHeight(50);
        presetList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff111722));
        presetList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff303948));
        presetList.setOutlineThickness(1);
        presetList.setMultipleSelectionEnabled(false);
        addAndMakeVisible(presetList);

        favoriteButton.setButtonText("+  FAVORITE");
        favoriteButton.setTooltip("Save this preset to your favorites");
        favoriteButton.onClick = [this]
        {
            if (selectedEntry < 0 || selectedEntry >= static_cast<int>(filteredEntries.size()))
                return;
            const auto id = filteredEntries[static_cast<size_t>(selectedEntry)].id;
            proc.setPresetFavorite(id, !proc.isPresetFavorite(id));
            updateDetails();
            refreshList();
        };
        addAndMakeVisible(favoriteButton);

        loadButton.setButtonText("LOAD PRESET");
        loadButton.getProperties().set("btnType", "ott");
        loadButton.onClick = [this]
        {
            if (selectedEntry < 0 || selectedEntry >= static_cast<int>(filteredEntries.size()))
                return;
            const auto& entry = filteredEntries[static_cast<size_t>(selectedEntry)];
            if (entry.isUserPreset)
            {
                if (loadUserPreset)
                    loadUserPreset(entry.userFile);
            }
            else if (loadPreset)
            {
                loadPreset(entry.programIndex);
            }
        };
        addAndMakeVisible(loadButton);

        saveUserButton.setButtonText("SAVE AS...");
        saveUserButton.setTooltip("Save the current full chain as a user preset");
        saveUserButton.onClick = [this] { if (saveUserPreset) saveUserPreset(); };
        addAndMakeVisible(saveUserButton);

        importUserButton.setButtonText("IMPORT .VOX");
        importUserButton.setTooltip("Load a .voxpreset file from disk");
        importUserButton.onClick = [this] { if (importUserPreset) importUserPreset(); };
        addAndMakeVisible(importUserButton);

        closeButton.setButtonText("CLOSE  [X]");
        closeButton.onClick = [this]
        {
            if (closeBrowser)
                closeBrowser();
        };
        addAndMakeVisible(closeButton);

        refreshList();
    }

    void openForProgram(int programIndex)
    {
        searchBox.clear();
        favoritesOnly.setToggleState(false, juce::dontSendNotification);
        roleBox.setSelectedId(1, juce::dontSendNotification);

        const auto info = proc.getPresetCatalogInfo(programIndex);
        int categoryId = 1;
        const auto categories = ApexVocalSuiteProcessor::getPresetCategories();
        for (int i = 0; i < categories.size(); ++i)
            if (categories[i] == info.category)
                categoryId = i + 2;
        categoryBox.setSelectedId(categoryId, juce::dontSendNotification);
        refreshList(programIndex);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        closeButton.setBounds(b.getRight() - 150, 18, 124, 32);
        categoryBox.setBounds(28, 102, 250, 34);
        roleBox.setBounds(290, 102, 164, 34);
        searchBox.setBounds(466, 102, 560, 34);
        favoritesOnly.setBounds(1040, 102, 170, 34);
        presetList.setBounds(28, 154, 770, b.getHeight() - 184);
        favoriteButton.setBounds(832, b.getBottom() - 66, 122, 38);
        loadButton.setBounds(962, b.getBottom() - 66, 164, 38);
        saveUserButton.setBounds(1134, b.getBottom() - 66, 122, 38);
        importUserButton.setBounds(1264, b.getBottom() - 66, 122, 38);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.fillAll(juce::Colour(0xff090d13));

        juce::ColourGradient bg(juce::Colour(0xff172130), 0.0f, 0.0f,
                                juce::Colour(0xff0a0e15), bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(bounds.reduced(10.0f), 10.0f);

        g.setColour(juce::Colour(0xfff0c45b));
        g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
        g.drawText("APEX  /  PRESET SUITE", 30, 22, 800, 34, juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffaeb9ca));
        g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
        g.drawText("Curated vocal starting points  ·  audition by role  ·  load only when you choose",
                   32, 58, 900, 20, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xff121a25));
        g.fillRoundedRectangle(juce::Rectangle<float>(28.0f, 148.0f, 770.0f, static_cast<float>(getHeight() - 176)), 7.0f);
        g.setColour(juce::Colour(0xff121a25));
        g.fillRoundedRectangle(juce::Rectangle<float>(816.0f, 96.0f, 596.0f, static_cast<float>(getHeight() - 124)), 7.0f);

        g.setColour(juce::Colour(0xfff0c45b));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("BROWSE THE LIBRARY", 34, 138, 220, 14, juce::Justification::centredLeft, false);
        g.drawText("PRESET DETAILS", 838, 116, 240, 16, juce::Justification::centredLeft, false);

        if (selectedEntry < 0)
        {
            g.setColour(juce::Colour(0xffb7c1d0));
            g.setFont(juce::FontOptions(13.0f));
            g.drawFittedText("No presets match these filters yet.\nMore styles are being curated for this category.",
                             juce::Rectangle<int>(842, 190, 540, 100), juce::Justification::topLeft, 3);
        }

        g.setColour(juce::Colour(0x66f0c45b));
        g.drawRoundedRectangle(bounds.reduced(10.0f), 10.0f, 1.2f);
    }

private:
    struct BrowserEntry
    {
        int programIndex = -1;
        bool isUserPreset = false;
        juce::File userFile;
        juce::String id, name, category, role, references, description, tags;
    };

    int getNumRows() override { return static_cast<int>(filteredEntries.size()); }

    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (row < 0 || row >= static_cast<int>(filteredEntries.size()))
            return;

        const auto& entry = filteredEntries[static_cast<size_t>(row)];
        auto r = juce::Rectangle<float>(3.0f, 2.0f, static_cast<float>(width) - 8.0f, static_cast<float>(height) - 4.0f);
        g.setColour(selected ? juce::Colour(0xff29374a) : juce::Colour(0xff151e2a));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(selected ? juce::Colour(0xfff0c45b) : juce::Colour(0x353d4c5d));
        g.drawRoundedRectangle(r, 5.0f, selected ? 1.2f : 0.8f);

        const bool favorite = proc.isPresetFavorite(entry.id);
        g.setColour(favorite ? juce::Colour(0xffffd66b) : juce::Colour(0xff718096));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(favorite ? "*" : "+", 12, 5, 24, 20, juce::Justification::centred, false);

        g.setColour(juce::Colour(0xfff2f5fa));
        g.setFont(juce::FontOptions(11.2f, juce::Font::bold));
        g.drawText(entry.name, 42, 4, width - 58, 20,
                   juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xffa7b3c5));
        g.setFont(juce::FontOptions(8.7f, juce::Font::plain));
        g.drawText(entry.category.toUpperCase() + "  ·  " + entry.role.toUpperCase() + "  ·  " + entry.references,
                   42, 25, width - 58, 17, juce::Justification::centredLeft, false);
    }

    void selectedRowsChanged(int row) override
    {
        selectedEntry = (row >= 0 && row < static_cast<int>(filteredEntries.size())) ? row : -1;
        updateDetails();
    }

    void refreshList(int preferredProgram = -1)
    {
        const juce::String oldSelectedId = selectedEntry >= 0 && selectedEntry < static_cast<int>(filteredEntries.size())
                                         ? filteredEntries[static_cast<size_t>(selectedEntry)].id : juce::String();
        filteredEntries.clear();

        const int categoryId = categoryBox.getSelectedId();
        const auto categories = ApexVocalSuiteProcessor::getPresetCategories();
        const int userCategoryId = categories.size() + 2;
        const bool userCategoryOnly = categoryId == userCategoryId;
        const auto category = categoryId > 1 && categoryId < userCategoryId
                            ? categories[categoryId - 2] : juce::String();
        const int roleId = roleBox.getSelectedId();
        const juce::String roleFilter = roleId == 2 ? "Lead"
                                      : roleId == 3 ? "Ad-lib"
                                      : roleId == 4 ? "Double"
                                      : roleId == 5 ? "Full Chain" : juce::String();
        const auto query = searchBox.getText().trim().toLowerCase();

        auto entryMatchesFilters = [&](const BrowserEntry& entry)
        {
            if (userCategoryOnly != entry.isUserPreset && categoryId != 1)
                return false;
            if (category.isNotEmpty() && entry.category != category)
                return false;
            if (roleFilter.isNotEmpty() && entry.role != roleFilter)
                return false;
            if (favoritesOnly.getToggleState() && !proc.isPresetFavorite(entry.id))
                return false;
            if (query.isNotEmpty())
            {
                const auto searchable = (entry.name + " " + entry.category + " " + entry.role + " "
                                       + entry.references + " " + entry.description + " " + entry.tags).toLowerCase();
                if (!searchable.contains(query))
                    return false;
            }
            return true;
        };

        if (!userCategoryOnly)
            for (int i = 0; i < proc.getNumPrograms(); ++i)
            {
                const auto info = proc.getPresetCatalogInfo(i);
                BrowserEntry entry;
                entry.programIndex = i;
                entry.id = info.id;
                entry.name = proc.getProgramName(i);
                entry.category = info.category;
                entry.role = info.role;
                entry.references = info.references;
                entry.description = info.description;
                entry.tags = info.tags;
                if (entryMatchesFilters(entry))
                    filteredEntries.push_back(std::move(entry));
            }

        if (categoryId == 1 || userCategoryOnly)
        {
            juce::Array<juce::File> userFiles;
            proc.getDefaultUserPresetsFolder().findChildFiles(userFiles, juce::File::findFiles, false, "*.voxpreset");
            for (const auto& file : userFiles)
            {
                BrowserEntry entry;
                entry.isUserPreset = true;
                entry.userFile = file;
                entry.id = "user:" + file.getFullPathName();
                entry.name = file.getFileNameWithoutExtension();
                entry.category = "User Presets";
                entry.role = "User Preset";
                entry.references = "Your saved chain";
                entry.description = "Saved full-chain settings. Load to restore this complete user state.";
                entry.tags = "user, custom, saved";
                if (entryMatchesFilters(entry))
                    filteredEntries.push_back(std::move(entry));
            }
        }

        presetList.updateContent();
        presetList.deselectAllRows();
        int rowToSelect = -1;
        juce::String preferredId = oldSelectedId;
        if (preferredProgram >= 0)
            preferredId = proc.getPresetCatalogInfo(preferredProgram).id;
        for (int row = 0; row < static_cast<int>(filteredEntries.size()); ++row)
            if (filteredEntries[static_cast<size_t>(row)].id == preferredId)
            {
                rowToSelect = row;
                break;
            }
        if (rowToSelect < 0 && !filteredEntries.empty())
            rowToSelect = 0;
        if (rowToSelect >= 0)
            presetList.selectRow(rowToSelect, juce::sendNotification);
        else
        {
            selectedEntry = -1;
            updateDetails();
        }

        repaint();
    }

    void updateDetails()
    {
        const bool hasSelection = selectedEntry >= 0 && selectedEntry < static_cast<int>(filteredEntries.size());
        loadButton.setEnabled(hasSelection);
        favoriteButton.setEnabled(hasSelection);
        if (!hasSelection)
        {
            favoriteButton.setButtonText("+  FAVORITE");
            detailName.clear();
            detailText.clear();
            repaint();
            return;
        }

        const auto& entry = filteredEntries[static_cast<size_t>(selectedEntry)];
        detailName = entry.name;
        detailText = entry.category.toUpperCase() + "  /  " + entry.role.toUpperCase()
                   + "\n\nSTYLE REFERENCES\n" + entry.references
                   + "\n\nWHAT IT DOES\n" + entry.description
                   + "\n\nSOUND TAGS\n" + entry.tags
                   + "\n\nStable ID\n" + entry.id;
        favoriteButton.setButtonText(proc.isPresetFavorite(entry.id) ? "*  FAVORITED" : "+  FAVORITE");
        repaint();
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        if (detailName.isEmpty())
            return;

        g.setColour(juce::Colour(0xfff0c45b));
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawFittedText(detailName, juce::Rectangle<int>(842, 145, 540, 58), juce::Justification::topLeft, 2);
        g.setColour(juce::Colour(0xffc1cada));
        g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
        g.drawFittedText(detailText, juce::Rectangle<int>(842, 216, 540, getHeight() - 305),
                         juce::Justification::topLeft, 14);
    }

    ApexVocalSuiteProcessor& proc;
    std::function<void(int)> loadPreset;
    std::function<void(const juce::File&)> loadUserPreset;
    std::function<void()> saveUserPreset;
    std::function<void()> importUserPreset;
    std::function<void()> closeBrowser;
    juce::ComboBox categoryBox, roleBox;
    juce::TextEditor searchBox;
    juce::ToggleButton favoritesOnly;
    juce::ListBox presetList;
    juce::TextButton favoriteButton, loadButton, saveUserButton, importUserButton, closeButton;
    std::vector<BrowserEntry> filteredEntries;
    int selectedEntry = -1;
    juce::String detailName, detailText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetBrowserComponent)
};

} // namespace apexgui

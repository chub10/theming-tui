#include <fstream>
#include <filesystem>
#include <ftxui/dom/table.hpp>
#include <iostream>
#include <string>
#include <vector>
#include "ftxui/component/component.hpp"
#include "ftxui/component/screen_interactive.hpp"
#include "ftxui/dom/elements.hpp"
#include "json.hpp"

using namespace ftxui;
namespace fs = std::filesystem;
using ordered_json = nlohmann::ordered_json;

fs::path getExecutableDir() {
    std::error_code ec;
    // Resolves /proc/self/exe without throwing exceptions on error
    fs::path exePath = fs::canonical("/proc/self/exe", ec);
    if (ec) {
        std::cerr << "Error finding executable path: " << ec.message() << '\n';
        return {};
    }
    return exePath.parent_path();
}

Color hexToColor(std::string hex) {
    if (!hex.empty() && hex[0] == '#') {
        hex.erase(0, 1);
    }
    unsigned int value = std::stoul(hex, nullptr, 16);
    uint8_t r = (value >> 16) & 0xFF;
    uint8_t g = (value >> 8) & 0xFF;
    uint8_t b = value & 0xFF;
    return Color::RGB(r, g, b);
}

// Helper to build a sidebar + content sub-tab group
Component makeSubTabs(const std::vector<std::string>* titles,
        int* selectedIndex,
        std::vector<Component> pages) {

    auto sidebar = Menu(titles, selectedIndex);
    auto content = Container::Tab(std::move(pages), selectedIndex);

    // Combine for keyboard/mouse event routing
    auto container = Container::Horizontal({
            sidebar,
            content,
            });

    // Render sidebar on the left, separator, and active page on the right
    return Renderer(container, [sidebar, content] {
            return hbox({
                    sidebar->Render() | size(WIDTH, EQUAL, 32),
                    separator(),
                    content->Render() | flex,
                    });
            });
}


ordered_json getColors(fs::path paletteFilePath) {
    ordered_json colors;

    // open file
    std::ifstream colorsFile(paletteFilePath);
    if (!colorsFile.is_open()) {
        std::cerr << "Could not open file." << std::endl;
    }

    //load json data
    try {
        // Parse the file stream into a json object
        colorsFile >> colors;

        // Close the file stream as it is no longer needed
        colorsFile.close();

        //find and replace variables
        for (auto& [key, value] : colors.items()) {
            if (value.get<std::string>()[0] != '#') {
                auto it = colors.find(value);
                if (it != colors.end()) {
                    value = it.value();
                } else {
                    std::cerr << "Could not replace variable." << std::endl;
                }
            }
        }
    } catch (const ordered_json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
    } catch (const ordered_json::type_error& e) {
        std::cerr << "Data structure mismatch: " << e.what() << std::endl;
    }

    return colors;
}

void generateOutput(ordered_json colors, fs::path templatesPath, fs::path outputPath) {
    //load template files
    std::vector<fs::path> templateFiles;
    try {
        if (fs::exists(templatesPath) && fs::is_directory(templatesPath)) {
            // Iterate through directory content
            for (const auto& entry : fs::directory_iterator(templatesPath)) {
                // Check if the current entry is a regular file
                if (entry.is_regular_file()) {
                    templateFiles.push_back(entry.path());
                }
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }

    // substitute text in all template files and write each one to a corresponding output file
    for (const auto& file : templateFiles) {

        // open template file
        std::ifstream templateFile(file);
        if (!templateFile.is_open()) {
            std::cerr << "Could not open file." << std::endl;
            return;
        }

        // store file contents
        std::vector<std::string> lines;
        std::string fileLine;
        while (getline(templateFile, fileLine)) {
            lines.push_back(fileLine);
        }
        templateFile.close();

        // perform find and replace on each line
        for (auto& line : lines) {
            for (const auto& [key, value] : colors.items()) {

                const std::string toFind = "{" + key + "}";
                const std::string toReplace = value.get<std::string>();

                size_t pos = 0;
                while ((pos = line.find(toFind, pos)) != std::string::npos) {
                    line.replace(pos, toFind.length(), toReplace);
                    pos += toReplace.length();
                }

            }
        }

        // write updated file
        std::ofstream outputFile(outputPath / file.filename());
        if (!outputFile.is_open()) {
            std::cerr << "Could not open file." << std::endl;
            return;
        }
        for (const auto& line : lines) {
            outputFile << line << '\n';
        }
        outputFile.close();

        std::cout << file.filename() << " generated.\n";
    }

}

Component createPalettePreview(ordered_json colors) {

    // terminal color preview
    auto termColorPreview = vbox({
            hbox({
                    text("  ") | bgcolor(hexToColor(colors.value("black", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("red", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("green", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("yellow", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("blue", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("magenta", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("cyan", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("white", "#000000"))),
                    }),
            hbox({
                    text("  ") | bgcolor(hexToColor(colors.value("blackBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("redBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("greenBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("yellowBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("blueBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("magentaBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("cyanBright", "#000000"))),
                    text("  ") | bgcolor(hexToColor(colors.value("whiteBright", "#000000"))),
                    })
    });

    // accent colors
    auto accentColorPreview = hbox({
            text("  ") | bgcolor(hexToColor(colors.value("accent1", "#000000"))),
            text("  ") | bgcolor(hexToColor(colors.value("accent2", "#000000"))),
            text("  ") | bgcolor(hexToColor(colors.value("accent3", "#000000"))),
            });

    // text preview
    std::vector<std::string> bgs = {"bg1", "bg2", "bg3", "hl1", "hl2", "hl3"};
    std::vector<std::string> fgs = {"fg1", "fg2", "fg3"};

    // create table
    std::vector<std::vector<std::string>> tableLabels;
    for (auto bg : bgs) {
        std::vector<std::string> temp;
        for (auto fg : fgs) {
            temp.push_back(fg + " on " + bg);
        }
        tableLabels.push_back(temp);
    }
    auto textTable = Table(tableLabels);

    // decorate table
    textTable.SelectAll().DecorateCells(borderEmpty);
    for (int i = 0; i < bgs.size(); i++) {
        textTable.SelectRow(i).DecorateCells(bgcolor(hexToColor(colors.value(bgs[i], "#000000"))));
    }
    for (int i = 0; i < fgs.size(); i++) {
        textTable.SelectColumn(i).DecorateCells(color(hexToColor(colors.value(fgs[i], "#000000"))));
    }

    Elements vboxElements;
    vboxElements.push_back(termColorPreview);
    vboxElements.push_back(separatorEmpty());
    vboxElements.push_back(accentColorPreview);
    vboxElements.push_back(separatorEmpty());
    vboxElements.push_back(textTable.Render());

    return Renderer([=] {
            return vbox(vboxElements) | bgcolor(hexToColor(colors.value("bg1", "#000000")));
            });
}

int main() {

    // initialize file paths
    const fs::path exeDir = getExecutableDir();
    if (exeDir.empty()) {
        return 1;
    }
    const fs::path palettesPath = exeDir / "palettes";
    const fs::path templatesPath = exeDir / "templates";
    const fs::path outputPath = exeDir / "output";

    // load palette files
    std::vector<fs::path> paletteFiles;
    std::vector<std::string> paletteFileNames;
    try {
        if (fs::exists(palettesPath) && fs::is_directory(palettesPath)) {
            // Iterate through directory content
            for (const auto& entry : fs::directory_iterator(palettesPath)) {
                // Check if the current entry is a regular file
                if (entry.is_regular_file()) {
                    paletteFiles.push_back(entry.path());
                    paletteFileNames.push_back(entry.path().filename().string());
                }
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }

    // top tab bar
    std::vector<std::string> mainTabTitles = {"Palettes", "Config"};
    int mainIndex = 0;
    auto tabBar = Toggle(&mainTabTitles, &mainIndex);

    // palettes tab

    // generate palette pages
    std::vector<Component> pages;
    for (auto i : paletteFiles) {
        pages.push_back(createPalettePreview(getColors(i)));
    }

    int paletteIndex = 0;
    auto palettesTab = makeSubTabs(&paletteFileNames, &paletteIndex, pages);

    // config tab
    auto configTab = Renderer([] {
            return vbox({
                    text("todo"),
                    }) |
            center;
            });

    //generateOutput(getColors(paletteFiles[0]), templatesPath, outputPath);


    // drawing content to screen
    auto mainContent = Container::Tab(
            {
            palettesTab,
            configTab,
            },
            &mainIndex);

    auto rootContainer = Container::Vertical({
            tabBar,
            mainContent,
            });

    auto rootRenderer = Renderer(rootContainer, [&] {
            return vbox({
                    tabBar->Render(),
                    separator(),
                    mainContent->Render() | flex,
                    }) |
            border;
            });

    auto screen = ScreenInteractive::Fullscreen();
    screen.Loop(rootRenderer);
    return 0;
}

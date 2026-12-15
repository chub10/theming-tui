#include <fstream>
#include <filesystem>
#include <ftxui/dom/table.hpp>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "ftxui/component/component.hpp"
#include "ftxui/component/screen_interactive.hpp"
#include "ftxui/dom/elements.hpp"
#include "json.hpp"

using namespace ftxui;
namespace fs = std::filesystem;
using json = nlohmann::json;

std::vector<std::string> logs;

const std::vector<std::string> expectedKeys = {
    "black", "red", "green", "yellow", "blue", "magenta", "cyan", "white",
    "blackBright", "redBright", "greenBright", "yellowBright", "blueBright", "magentaBright", "cyanBright", "whiteBright",
    "bg1", "bg2", "bg3", "fg1", "fg2", "fg3",
    "hl1", "hl2", "hl3", "accent1", "accent2", "accent3"
};
const std::unordered_map<std::string, std::string> fallbackColors = {
    {"black", "#000000"},
    {"red", "#000000"},
    {"green", "#000000"},
    {"yellow", "#000000"},
    {"blue", "#000000"},
    {"magenta", "#000000"},
    {"cyan", "#000000"},
    {"white", "#000000"},

    {"blackBright", "#000000"},
    {"redBright", "#000000"},
    {"greenBright", "#000000"},
    {"yellowBright", "#000000"},
    {"blueBright", "#000000"},
    {"magentaBright", "#000000"},
    {"cyanBright", "#000000"},
    {"whiteBright", "#000000"},

    {"bg1", "#000000"},
    {"bg2", "#000000"},
    {"bg3", "#000000"},

    {"fg1", "#000000"},
    {"fg2", "#000000"},
    {"fg3", "#000000"},

    {"hl1", "#000000"},
    {"hl2", "#000000"},
    {"hl3", "#000000"},

    {"accent1", "#000000"},
    {"accent2", "#000000"},
    {"accent3", "#000000"}
};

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
    try {
        unsigned int value = std::stoul(hex, nullptr, 16);
        uint8_t r = (value >> 16) & 0xFF;
        uint8_t g = (value >> 8) & 0xFF;
        uint8_t b = value & 0xFF;
        return Color::RGB(r, g, b);
    }
    catch (...) {
        return Color::RGB(0, 0, 0);
    }
}

bool isValidHexColor(std::string hex) {
    // ensure first character is # and there are 7 characters total
    if (hex[0] != '#' || hex.length() != 7) {
        return false;
    }
    return std::all_of(hex.begin() + 1, hex.end(), [](unsigned char c) {
            return std::isxdigit(c);
            });
}

void substituteColorVariables(std::unordered_map<std::string, std::string>& colors) {
    for (auto& key : expectedKeys) {
        auto it = colors.find(key);
        // only substitute values that exist and aren't already valid
        if (it != colors.end() && !isValidHexColor(it->second)) {

            std::string& value = it->second;
            std::unordered_map<std::string, bool> vis;
            vis[key] = true;
            bool going = true;

            while (!isValidHexColor(value) && going) {
                auto it2 = colors.find(value);
                // prevent infinite loop if two colors point to each other
                if (it2 != colors.end() && !vis[it2->first]) {
                    value = it2->second;
                    vis[it2->first] = true;
                } else {
                    // skip if no valid color is found
                    value = ""; // mark this value as invalid
                    going = false;
                }
            }

        }
    }
}

std::unordered_map<std::string, std::string> getColors(fs::path paletteFilePath) {
    json colorsJson;
    std::unordered_map<std::string, std::string> colors;

    // open file
    std::ifstream colorsFile(paletteFilePath);
    if (!colorsFile.is_open()) {
        std::cerr << "Could not open file." << std::endl;
    }

    //load json data
    try {
        // Parse the file stream into a json object
        colorsFile >> colorsJson;

        // Close the file stream as it is no longer needed
        colorsFile.close();

        // convert json into unordered_map
        colors = colorsJson.get<std::unordered_map<std::string, std::string>>();

        //find and replace variables
        substituteColorVariables(colors);

    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
    } catch (const json::type_error& e) {
        std::cerr << "Data structure mismatch: " << e.what() << std::endl;
    }

    return colors;
}

bool generateOutput(const std::unordered_map<std::string, std::string>& colors, fs::path templatesPath, fs::path outputPath) {

    // check that all colors are defined
    std::string invalidKeys = "";
    for (auto& key : expectedKeys) {
        auto it = colors.find(key);
        if (it == colors.end() || !isValidHexColor(it->second)) {
            invalidKeys += key + ", ";
        }
    }
    if (!invalidKeys.empty()) {
        logs.push_back("ERROR: The following colors are not defined properly:");
        logs.push_back(invalidKeys.erase(invalidKeys.length() - 2));
        return false;
    }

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
            return false;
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
            for (const auto& [key, value] : colors) {

                const std::string toFind = "{" + key + "}";
                const std::string toReplace = value;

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
            return false;
        }
        for (const auto& line : lines) {
            outputFile << line << '\n';
        }
        outputFile.close();

        logs.push_back(file.filename().string() + " generated.");
    }

    return true;
}

void applyTheme(fs::path exeDir) {
    fs::path scriptPath = exeDir / "apply.sh";

    if (!fs::exists(scriptPath)) {
        std::cerr << "Script not found: " << scriptPath << "\n";
        return;
    }

    std::system(scriptPath.string().c_str());
}

Element createPalettePreview(const std::unordered_map<std::string, std::string>& colorData) {

    // load all available color data
    std::unordered_map<std::string, std::string> colors = fallbackColors;
    for (auto& [key, value] : colorData) {
        colors[key] = value;
    }

    // terminal color preview
    auto termColorPreview = vbox({
            hbox({
                    text("  ") | bgcolor(hexToColor(colors.at("black"))),
                    text("  ") | bgcolor(hexToColor(colors.at("red"))),
                    text("  ") | bgcolor(hexToColor(colors.at("green"))),
                    text("  ") | bgcolor(hexToColor(colors.at("yellow"))),
                    text("  ") | bgcolor(hexToColor(colors.at("blue"))),
                    text("  ") | bgcolor(hexToColor(colors.at("magenta"))),
                    text("  ") | bgcolor(hexToColor(colors.at("cyan"))),
                    text("  ") | bgcolor(hexToColor(colors.at("white"))),
                    }),
            hbox({
                    text("  ") | bgcolor(hexToColor(colors.at("blackBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("redBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("greenBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("yellowBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("blueBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("magentaBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("cyanBright"))),
                    text("  ") | bgcolor(hexToColor(colors.at("whiteBright"))),
                    })
    });

    // accent colors
    auto accentColorPreview = hbox({
            text("  ") | bgcolor(hexToColor(colors.at("accent1"))),
            text("  ") | bgcolor(hexToColor(colors.at("accent2"))),
            text("  ") | bgcolor(hexToColor(colors.at("accent3"))),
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
        textTable.SelectRow(i).DecorateCells(bgcolor(hexToColor(colors.at(bgs[i]))));
    }
    for (int i = 0; i < fgs.size(); i++) {
        textTable.SelectColumn(i).DecorateCells(color(hexToColor(colors.at(fgs[i]))));
    }

    Elements paletteVboxElements;
    paletteVboxElements.push_back(termColorPreview);
    paletteVboxElements.push_back(separatorEmpty());
    paletteVboxElements.push_back(accentColorPreview);
    paletteVboxElements.push_back(separatorEmpty());
    paletteVboxElements.push_back(textTable.Render());

    auto paletteVbox = vbox(paletteVboxElements) | bgcolor(hexToColor(colors.at("bg1")));

    return paletteVbox;
}


Component createPalettePage(const std::unordered_map<std::string, std::string>& colors) {

    return Renderer([=] {
            return vbox({
                    createPalettePreview(colors) | flex,
                    separator(),
                    text("(Enter) Apply theme | (q) Quit"),
                    separator()
                    }) | flex;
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

    // generate palette pages
    std::vector<Component> pages;
    for (auto i : paletteFiles) {
        pages.push_back(createPalettePage(getColors(i)));
    }

    int selectedPaletteIndex = 0;

    // listen for enter key to apply selected palette
    MenuOption option;
    option.on_enter = [&] {
        if (generateOutput(getColors(paletteFiles[selectedPaletteIndex]), templatesPath, outputPath)) {
            applyTheme(exeDir);
        }
    };

    // drawing content to screen
    auto screen = ScreenInteractive::Fullscreen();
    auto sidebar = Menu(&paletteFileNames, &selectedPaletteIndex, option);

    auto logsRenderer = Renderer([&] {
            Elements lines;
            for (const auto line : logs) {
            lines.push_back(text(line));
            }
            return vbox(std::move(lines)) | focusPositionRelative(0.f, 1.f) | vscroll_indicator | frame | size(HEIGHT, EQUAL, 10);
            });

    auto tabContainer = Container::Tab(
            pages,
            &selectedPaletteIndex
            );

    auto contentContainer = Container::Vertical({
            tabContainer,
            logsRenderer
            });

    auto mainContainer = Container::Horizontal({
            sidebar,
            contentContainer
            });


    auto renderer = Renderer(mainContainer, [&] {
            return hbox({
                    sidebar->Render(),
                    separator(),
                    contentContainer->Render() | flex,
                    }) | border;
            });

    // global input handling
    renderer |= CatchEvent([&](Event event) {
            if (event == Event::Character('q')) {
            screen.ExitLoopClosure()();
            return true;
            }
            return false;
            });

    screen.Loop(renderer);
    return 0;
}

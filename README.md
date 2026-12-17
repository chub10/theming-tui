# theming-tui
A tool to automate the application of custom color palettes to any program.

# Usage
1. Download and extract the latest release
2. Add your desired template files to the `templates/` folder
3. Add your desired colorschemes to the `palettes/` folder
4. Add any necessary commands to copy or apply the generated files in `apply.sh`
5. Run `./program` in the project folder

For the program to work, `program`, `apply.sh`, `palettes/`, `templates/`, and `output/` must all be in the same directory.

Colorschemes are stored as JSON files. When you apply a colorscheme, all files in `templates/` are copied into `output/` with find-and-replace applied to all color variables. Add placeholders for color variables in template files by surrounding the color name in curly brackets. See [examples](./examples/) for more help.

`apply.sh` automatically runs after all files have been copied.

# Credits
Heavily inspired by [pywal](https://github.com/dylanaraps/pywal).

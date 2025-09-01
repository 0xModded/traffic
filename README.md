# Traffic Simulation Demo (SFML)

![Screenshot](screenshot.png)

A simple intersection traffic simulation built with SFML in C++. Includes horizontal and vertical traffic, timed stoplights, realistic car queueing, and adjustable traffic density.

---

**How to Run**
- Download and unzip all files in this repo to a folder.
- Make sure these files are together:
  - `traffic.exe`
  - `traffic.cpp`
  - `sfml-graphics-2.dll`
  - `sfml-window-2.dll`
  - `sfml-system-2.dll`
  - `arial.ttf` (see note on font below)
- Double-click `traffic.exe` to start the simulation.

---

**Controls**
- **Up Arrow**: Increase max cars in simulation
- **Down Arrow**: Decrease max cars
- **Close Window**: Quit

---

**Building from Source**
- Requires [SFML 2.x](https://www.sfml-dev.org/).
- Command example (Windows, MinGW):
g++ -std=c++17 traffic.cpp -o traffic.exe -lsfml-graphics -lsfml-window -lsfml-system
- Make sure all DLLs and font are present in the same directory as your `traffic.exe`.

---

**Font License**
- `arial.ttf` is distributed here for demo/testing convenience only and is property of Microsoft. If you distribute or fork this repo, please use a free/open font such as [Liberation Sans](https://github.com/liberationfonts/liberation-fonts) or [DejaVu Sans](https://dejavu-fonts.github.io/).

---

**SFML DLLs License**
- SFML libraries are distributed under the [zlib/libpng license](https://www.sfml-dev.org/license.php).
- See LICENSE for details.

---

**Screenshot**

![Demo Screenshot](screenshot.png)

---

**Credit**
- Simulation by [Your Name].
- Built with [SFML](https://www.sfml-dev.org/).


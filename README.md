# VNM-Switch (Homebrew)
## Visual Novel Maker 


A Nintendo Switch homebrew visual novel engine built using **SDL2**, **SDL_mixer**, and **nlohmann/json**.  
This project is designed to run directly on the Nintendo Switch using homebrew tools, providing a smooth, console-style visual novel experience.

---

## 🧭 Overview

This visual novel engine allows you to:

- Display story text with smooth character-by-character scrolling.
- Load background images and timed sound effects from JSON story files.
- Play music tracks per story page with fade-in/fade-out support.
- Support branching storylines with player choices.
- Save and load game progress on the Switch SD card.

---

## ✨ Features

- **JSON-based Story** – Fully customizable using JSON.
- **Text Scrolling** – Classic visual novel-style gradual reveal.
- **Timed Sound Effects** – Add SFX at exact timestamps.
- **Background Music** – Per-page music with fade effects.
- **Branching Choices** – Player decisions lead to different paths.
- **Save/Load System** – Saves in `sdmc:/config/story_save.dat`.
- **Optimized for Switch** – Runs via SDL2 in homebrew environment.

---

## 🛠️ Installation / Build

### Requirements

- [devkitPro](https://devkitpro.org/wiki/Getting_Started)
- [SDL2 for devkitPro](https://devkitpro.org/wiki/SDL2)
- [SDL2_mixer for devkitPro](https://devkitpro.org/wiki/SDL2_mixer)
- `make` build system

### Build Steps

## 1.	Clone this repository:
---

```bash
git clone https://github.com/yourusername/nx-hbmenu-visual-novel.git
cd nx-hbmenu-visual-novel/game
```

## 2.	Build the project:

```bash  
make
```

The resulting game.nro (or .elf) can be copied to your Switch SD card in the homebrew folder.
		Copy the resulting game.nro (or .elf) to your Nintendo Switch SD card inside the /switch/ folder.

## 4.	Launch via hbmenu.

---
## 🎮 Controls
```bash  
Button	      Action
A	          Advance text / Select choice
B	          Return to menu
Up / Down	  Navigate choices
X             Save progress
Plus          Open inventory (Use items)
```
---

## 📂 File Structure
```bash  
game/
├── include/        # Header files (.hpp)
├── source/         # C++ source files (.cpp)
├── assets/         # Images, music, and sounds
├── story.json      # Story definition file
└── Makefile        # Build configuration
```

## 📜 JSON Story Example
```
{
  "pages": [
    {
      "text": "Welcome to the story!",
      "bgImage": "assets/bg.png",
      "musicFile": "assets/menu.ogg",
      "musicFadeIn": 1.0,
      "musicFadeOut": 0.5,
      "soundEffects": [
        { "file": "assets/pageflip.wav", "delay": 0.5 }
      ],
      "choices": [
        { "text": "Start", "nextPage": 1 },
        { "text": "Exit", "nextPage": 99 }
      ]
    }
  ]
}
```
## 💾 Save Data

Progress is automatically saved and loaded from:

sdmc:/config/story_save.dat

The file is encrypted using a simple XOR cipher for tamper resistance.

## 🧑‍💻 Tips for Contributors
```
Adding New Story Pages
	1	Open story.json.
	2	Add a new entry to the "pages" array with:
	◦	"text": The dialogue or narration.
	◦	"bgImage": Background image path.
	◦	"musicFile" (optional): Music to play for that page.
	◦	"soundEffects" (optional): Array of SFX with "file" and "delay".
	◦	"choices" (optional): Array of choices with "text" and "nextPage" indices.
```

## Example:
```
{
  "text": "You stand at the crossroads. Which way will you go?",
  "bgImage": "assets/crossroads.png",
  "musicFile": "assets/mystery_theme.ogg",
  "soundEffects": [
    { "file": "assets/wind.wav", "delay": 1.5 }
  ],
  "choices": [
    { "text": "Go left", "nextPage": 2 },
    { "text": "Go right", "nextPage": 3 }
  ]
}
```
## Music Tips

	•	Use OGG or MP3 files for background music.
	•	Set "musicFadeIn" and "musicFadeOut" for smooth transitions.
	•	To stop music completely, set "stopMusic": true in the page object.

## 🙏 Credits

	•	SDL2 / SDL_mixer – libsdl.org
	•	nlohmann/json – GitHub
	•	Original homebrew visual novel engine by DcNigma

## License
This project is licensed under the MIT License – see the **LICENSE** file for details.

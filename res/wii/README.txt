OpenXcom - Nintendo Wii Port
============================

Installation
------------
Copy the entire contents of the build output directory to the root of your SD
card or USB drive. The expected layout is:

  /apps/openxcom/
    /boot.dol       - The OpenXcom executable
    /meta.xml       - Application metadata
    /icon.png       - HBC icon (128x48)
    /TFTD/          - TFTD game data
    /UFO/           - UFO: Enemy Unknown game data
    /common/        - Shared data
    /standard/      - Standard data

Running the Game
----------------
1. Connect the SD card or USB drive to the Wii.
2. Launch the Homebrew Channel.
3. Select "OpenXcom" from the app list.

Notes
-----
- A USB keyboard is required for text input (soldier names, base names, etc.).
- The game requires the original UFO: Enemy Unknown or TFTD data files.
- Save games are stored in the /standard/ directory.

Optional MIDI Music Support
---------------------------
By default, the game uses Adlib (YM3812) music. To enable MIDI music (MUSIC_GM /
MUSIC_MIDI formats), place a General MIDI soundfont file named "midi.sf2" in the
installation directory, for example:

  /apps/openxcom/midi.sf2

Any standard SF2 soundfont will work. A small General MIDI soundfont (1-5 MB) is
required due to the Wii's limited RAM, but should be sufficient for XCOM's
music. The game will automatically detect and configure the soundfont at
startup.

To use MIDI music, set the "Preferred Music Format" option to "GM" or "MIDI" in
the in-game Options > Audio menu, or launch with:

  -preferredMusic 7   (GM)
  -preferredMusic 8   (MIDI)

Without a soundfont, MIDI music will not play and the game will fall back to the
next available format in the priority chain.

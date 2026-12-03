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

Optional General MIDI Music Support
-----------------------------------
By default, the game uses Adlib (YM3812) music. To enable General MIDI music,
the Wii build of SDL_mixer uses the Timidity MIDI synthesizer. It looks for a
timidity.cfg file and a sibling instruments/ directory of .pat sample files
under /etc/timidity/ on your SD card or USB drive.

To set this up, download the Timidity data package:

  https://www.libsdl.org/projects/old/SDL_mixer/timidity/timidity.tar.gz

Extract the archive and install the resulting timidity.cfg and instruments/
directory to /etc/timidity/ at the root of your SD card or USB drive:

  /etc/timidity/
    /timidity.cfg   - Timidity configuration (maps GM instruments)
    /instruments/   - .pat sample files referenced by timidity.cfg

The game will automatically detect and configure Timidity at startup.

To use General MIDI music, set the "Preferred Music Format" option to "GM" or
"MIDI" in the in-game Options > Audio menu, or launch with:

  -preferredMusic 7   (GM)
  -preferredMusic 8   (MIDI)

Without the Timidity data in place, General MIDI music will not play and the
game will fall back to the next available format in the priority chain.

Optional Digital Music Formats (OGG / MP3 / WAV)
------------------------------------------------
The game also supports digital music in OGG, MP3, and WAV formats (FLAC is not
supported due to missing backend stuff). These will get you the best sound on
the Wii due to not being limited by its CPU or RAM.

To use digital music, place audio files in the SOUND/ directory of your game
data. File names are not case sensitive. For example, to add OGG music for the
UFO game:

  /apps/openxcom/UFO/SOUND/
    gmgeo.ogg
    gminter.ogg
    gmdefend.ogg
    gmenbase.ogg
    gmlose.ogg
    gmmars.ogg
    gmnewmar.ogg
    gmstory.ogg
    gmtactic.ogg
    gmwin.ogg
    gmintro1.ogg
    gmintro2.ogg
    gmintro3.ogg

The same track names apply for TFTD (place files in /apps/openxcom/TFTD/SOUND/
instead). You may mix formats freely — for example, use OGG for most tracks and
MP3 for a few others. The game picks the first matching format in its priority
chain for each track independently.

To select a digital format, set "Preferred Music Format" in the in-game
Options > Audio menu, or launch with one of the following:

  -preferredMusic 2   (OGG)
  -preferredMusic 3   (MP3)
  -preferredMusic 5   (WAV)

If no file of the preferred format exists for a given track, the game will
fall through the priority chain (FLAC, OGG, MP3, MOD, WAV, ADLIB, GM, MIDI)
and use the first format it finds.

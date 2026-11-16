# Audio formats

How sounds are played (voices, output modes, music fall-back) is in
[../behaviour/audio.md](../behaviour/audio.md). This page covers the files.

## Sound effects (`.vag` names, `.aif` data)

- **Names.** Sound names stored in the game data end in `.vag`. The game rewrites such a name to
  lower case with the extension `.aif` and loads that file. [DERIVED; verify: trace the files
  opened when a sound first plays.] The `.vag` names are presumably left over from the PlayStation
  version, whose sound format has that extension. [UNKNOWN]
- **Files.** Checked on a retail copy [OBSERVED]: all 325 `.aif` files in the archive are AIFF
  (`FORM` ... `AIFF`), mono, 16-bit.
- **Accepted containers.** [DERIVED; verify: substitute files of each kind in loose-files mode.]
  - **AIFF** (big-endian; [COMMUNITY: Apple's Audio Interchange File Format specification]): the
    `COMM` and `SSND` chunks; **mono, 8- or 16-bit only**. 8-bit samples are converted to unsigned
    by flipping the sign bit; 16-bit samples are byte-swapped to little-endian.
  - **RIFF/WAVE**: a `fmt ` chunk of at least 0x0E bytes and a `data` chunk; chunks are padded to
    even sizes as RIFF requires.
- **Sample rate.** The rate in `COMM` is an 80-bit extended float. The game reads it as an
  integer taken from the top 16 bits of the mantissa, shifted according to the low bits of the
  exponent, rather than as a general float. Integer rates up to 65535 Hz therefore come out exact;
  the treatment of fractional or unusual rates is [UNKNOWN]. [DERIVED; verify by playing files with
  unusual rates in loose-files mode.]

## Music streams

- **Location.** `<movies path>game data\music\<theme>.<n>`, where the movies path is a registry
  value ([../interfaces.md](../interfaces.md)) and `<n>` a track number. [DERIVED for the path
  rule; OBSERVED for the files: the retail disc has 5 tracks each for the themes arctic, dino,
  mars, sandybay and xalax, and one each for bonus and menu.]
- **Format.** Despite the numeric extension, each file is a **RIFF/WAVE file with Microsoft ADPCM
  data** (format tag 2). [OBSERVED: all music files on the retail disc are RIFF/WAVE, format tag 2,
  stereo, 22,050 Hz, 4 bits per sample, with a `fact` chunk.] The game accepts 1 or 2 channels and
  at most 7 coefficient pairs, and recognises the `fmt `, `fact` and `data` chunks. [DERIVED]
  Microsoft ADPCM itself is [COMMUNITY: Microsoft's multimedia standards documentation of
  `WAVE_FORMAT_ADPCM`].
- **Access.** The streams are read directly from disc or install directory, not through the
  archive. [OBSERVED: they are separate files outside the archive.]

## Ogg Vorbis

The executable contains a stock Ogg Vorbis decoder (libvorbis 1.0 release candidate 1 with libogg)
and a streaming player that reads a file in 0x1000-byte pieces and plays it as 16-bit PCM.
[DERIVED; no black-box check known while no file for it is known.] Which files it plays is [UNKNOWN]: there is no `.ogg` file in the retail archive or on the
retail disc [OBSERVED]. Perhaps it was meant for spoken commentary. [UNKNOWN]

## Open questions

- What the Ogg Vorbis player plays. [UNKNOWN]

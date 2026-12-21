#ifndef SCREENSHOT_H
#define SCREENSHOT_H


struct sFileName;

// Screenshot writer (0x4bb1b0 - 0x4bb630): copies the front buffer into "<dir>\PhotoNNN.bmp".
// The names are guesses.

void SetScreenShotDirectory(const sFileName* p_dir); // set the photo directory and enable screenshots. UNSURE-NAME
void TakeScreenShot(); // UNSURE-NAME

// Window rectangle helpers GetWindowWidth - GetWindowTop: Window Setup.h.

#endif // SCREENSHOT_H

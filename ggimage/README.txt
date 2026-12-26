GGIMAGE
A mouse only image viewer for Windows and Linux. Start it, pick a folder, look at the images in it. Cancel closes it.

  Windows   ggimage_prebuilt.exe
  Linux     ggimage_linux (64 bit PC, any distribution). If it doesn't start: chmod +x ggimage_linux

MOUSE
  Left click       next image (after the last comes the first)
  Right click      previous image
  Wheel            zoom in and out around the pointer
  Middle click     switch between lanczos3 and pixel perfect
  Left drag        move the image around when it is bigger than the window

SIZES
  Images open at their true size, one image pixel on one screen pixel, whatever Windows' display scaling is.
  Images too big for the screen open as big as a maximized window could show them.
  The window takes the size of the image and follows it when you zoom, up to the size of a maximized window.
  Drag its edge and it keeps your size until the next image. Maximized it stays maximized.
  It never gets smaller than 200 x 120, so there is always something to click on.

  lanczos3       four notches of the wheel double the size. 100% and the size that fits the screen are always
                 among the steps. When shrinking, the filter covers every source pixel, so nothing flickers.
  pixel perfect  whole steps only: 1x 2x 3x ... up to 64x, and 1/2 1/3 1/4 ... below that (every 2nd, 3rd,
                 4th pixel). Switching to it goes to the closest step. Big images open at the biggest 1/n that fits.

  The title bar reads like this: cat.png in holiday, image 3/120, 4000x3000, 35% lanczos3

FORMATS
  Built in, the same on both systems:
    png, jpg (also progressive and print colors), webp, gif, bmp, ico, cur, tiff, tga, psd, qoi, pbm/pgm/ppm/pam
  Windows also opens what it has a decoder for: dds, jxr, and heic, avif, jxl or camera raw if the extension from
  the Store is installed. Linux also opens heic, avif, jxl, jp2, dds, exr, hdr, pcx, xcf when ImageMagick or ffmpeg
  is installed.
  What a file is decides its content, not its name, so a png called .jpg opens too. Damaged files show what is left
  of them, files that can't be read at all are skipped.
  Animations show their first frame. Photos are turned upright. Transparency shows a checkerboard.
  Not: svg. Images over 512 megapixels.
  Subfolders and hidden files are left out. Files are only read, never changed.

LINUX
  The folder dialog is the desktop's own, through zenity (GNOME, Xfce, most others) or kdialog (KDE). One of them is
  nearly always there. Without them, give it the folder: ./ggimage_linux ~/Pictures
  The window needs an X server; on Wayland that is XWayland, which every big desktop starts by itself. With
  fractional display scaling, Wayland may enlarge the window, then 100% is not exactly one pixel on one pixel.

BUILD
  build.bat   on Windows, makes both versions. Visual Studio Build Tools or g++ for Windows, and Zig for Linux,
              which is fetched into obj\zig the first time.
  build.sh    on Linux, needs only g++ or clang++.
  Raw C++17 and nothing but the system: all image formats are decoded by the code in here, on Linux even the window
  is made without a library. No Vulkan: images are resized on the CPU, so there is no limit from the graphics
  card's texture size.

  src\app.h            zoom steps, mouse, how big the window is
  src\resample.h       lanczos3 and pixel perfect drawing
  src\image.h          opens files, lists the folder, loads the neighbors ahead
  src\png.h jpeg.h webp.h tiff.h (with gif) simple.h (all the others)
  src\windows, linux   window, folder dialog, files
  src\ggimage.ico      the icon, drawn by tools\icons.py (the other candidates are in icons\)
  src\vp8_tables.inc  number tables of WebP, copied out of its specification by tools\webp_tables.ps1

  tests\               self test, build.bat runs it when obj\autotest exists. The words in that file say which parts:
                       all, or some of formats real speed damage window, and asan (memory checker), linux (in WSL),
                       samples (reference images made by the libraries in Blender 5.3, once)

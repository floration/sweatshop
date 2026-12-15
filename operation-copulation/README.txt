OPERATION COPULATION
An astrophotography business sim. Take commissions, buy and build gear, go out at night,
shoot the sky photon by photon, calibrate and stack in the darkroom, and deliver.
Raw Win32 + Vulkan in C++, no libraries.

build.bat   compiles operation-copulation.exe (Visual C++, or g++) and copies it to
            operation-copulation_prebuilt.exe. Shaders are recompiled into src\spv\*.inc
            when the Vulkan SDK's glslc is found; otherwise the committed .inc files are used.

HOW A JOB GOES
OFFICE      Pick a commission from the board. Each one wants a target with a minimum
            signal-to-noise ratio, a maximum star size (FWHM), round stars, and the whole
            object in the frame (some want it to fill the frame, in colour, or narrowband).
SHOP        Mounts (tripod, barn door, star tracker, alt-az, EQ, guided EQ), lenses and
            telescopes, DSLRs and cooled astro cameras, filters and accessories.
WORKBENCH   DIY builds with sliders that drive real physics: a barn-door tracker (hinge-to-rod
            distance sets the drive rate, a straight rod gives tangent error), a Bahtinov mask,
            a flat panel, a dew heater, a Peltier cooler box for a DSLR, an astro-modded DSLR
            (H-alpha gets through; wrong glass thickness shifts focus), an autofocuser.
RIG         Put the rig together. Shows field of view, plate scale, sampling, focal ratio.
OBSERVE     Pick a site (backyard to desert, Bortle 8 to 1) and night. Weather, moon,
            dew point and seeing are forecast. Then at the scope:
              Polar align  arrow keys / buttons; drift grows with the error
              Focus        rack the focuser on a bright star (Bahtinov spikes with the mask)
              Frame        move the field, see the target outline
              Plan         exposure, ISO/gain, filter, count, darks/flats/bias, with a live
                           CCD-equation prediction of signal, sky, dark and read noise
            Then START IMAGING and watch each sub come in. Clouds, dew, satellites, planes,
            temperature drift (refocus!), the target setting and dawn all happen.
DARKROOM    Calibrate (bias, darks, flats), choose average / median / sigma-clip, reject bad
            subs, background extraction, stretch, and deliver to the client for pay and
            reputation. Click a sub's bar to reject it, right-click to look at it.

KEYS
mouse        everything; the mouse wheel changes the value under the pointer
F1           physics overlay: the equations behind the current screen, with your numbers
F11 / Alt+Enter  toggle fullscreen (the game starts fullscreen; --windowed starts in a window).
             The 960x540 picture is scaled by whole numbers (2x on 1080p, 2x with borders on
             1440p, 4x on 4K) so every pixel stays sharp.
arrows       nudge polar alignment

THE PHYSICS
Five spectral bands (B, G, R, H-alpha, OIII) of real photon fluxes. Plate scale 206.265 x pixel /
focal length. Diffraction 1.03 lambda/D, seeing that worsens with airmass, defocus discs and
doughnuts (central obstruction), critical focus zone 4.88 lambda N^2, coma, field curvature,
chromatic aberration, diffraction spikes. Atmospheric extinction per airmass, sky glow from the
site's Bortle class plus moonlight plus lit clouds, light-pollution gradients. Earth rotation
trails on a tripod, polar alignment drift, periodic error, field rotation on alt-az mounts.
Dark current doubling every 6.3 C, amp glow, hot pixels, read noise, Poisson shot noise,
vignetting and dust donuts. Every sub is simulated; the darkroom really calibrates and stacks them.

SOURCE
sim.h sky, stars, targets, rendering a sub     process.h calibration, stacking, stretch, grading
game.h career, jobs, nights, saves             screens.h / screens2.h all the UI
catalog.h gear, sites and targets              font_chamfer.h the hand-drawn "Chamfer" font
vk.h Vulkan presenter                          audio.h synthesized sound
The save file is operation-copulation.sav next to the exe.
--shots runs a scripted career and writes screenshots and a log to test_results\ (build.bat does
this when obj\autotest exists).
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).

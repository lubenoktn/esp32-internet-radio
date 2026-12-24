# Oprava knižnice SD pred každým Buildom (spúšťa PlatformIO, viď extra_scripts v platformio.ini).
#
# Knižnica Adafruit ST7735/ST7789 si ako závislosť stiahne "SD" z registra PlatformIO.
# Tá je pre staré Arduino (AVR) a prekryje knižnicu SD z ESP32 frameworku. Build potom
# padne, napr.: 'm_audiofile' was not declared in this scope (ESP32-audioI2S),
# alebo "Architecture or board not supported" (Sd2PinMap.h).
# Preto jej obsah nahradíme knižnicou SD z ESP32 frameworku.
import shutil
from pathlib import Path

Import("env")  # noqa: F821 – dodá PlatformIO


def fix_sd():
    sd = Path(env.subst("$PROJECT_LIBDEPS_DIR")) / env.subst("$PIOENV") / "SD"  # noqa: F821
    # Sd2PinMap.h má len verzia pre AVR; ak tam nie je, netreba nič robiť.
    if not (sd / "src" / "utility" / "Sd2PinMap.h").is_file():
        return
    framework = env.PioPlatform().get_package_dir("framework-arduinoespressif32")  # noqa: F821
    esp_sd = Path(framework or "") / "libraries" / "SD"
    if not framework or not (esp_sd / "src" / "SD.h").is_file():
        print("fix_sd: knižnica SD v ESP32 frameworku sa nenašla, nič nemením")
        return
    # Súbor .piopm ostáva, aby PlatformIO knižnicu znova nesťahoval.
    for item in sd.iterdir():
        if item.name == ".piopm":
            continue
        if item.is_dir():
            shutil.rmtree(item)
        else:
            item.unlink()
    shutil.copytree(esp_sd, sd, dirs_exist_ok=True)
    print("fix_sd: knižnica SD (AVR) nahradená verziou pre ESP32")


fix_sd()

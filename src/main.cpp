#include <Arduino.h>
#include <FastLED.h>
#include <IRremote.hpp>

const uint8_t LED_STRIP_PIN = 2;
const uint8_t IR_RECEIVE_PIN = 3;
const uint16_t LED_COUNT = 19;
const uint8_t STARTING_BRIGHTNESS = 32;
const unsigned long COMMAND_FLASH_MS = 75;
const uint8_t FIRE_COOLING = 45;
const uint8_t FIRE_SPARKING = 125;
const uint8_t FIRE_FRAMES_PER_SECOND = 20;
const uint8_t CONFETTI_FRAMES_PER_SECOND = 45;
const uint8_t PACIFICA_FRAMES_PER_SECOND = 30;
const uint8_t LIGHTNING_FRAMES_PER_SECOND = 60;

enum class CommandAction {
  PowerOn,
  PowerOff,
  Red,
  Green,
  Blue,
  White,
  Scarlet,
  LightGreen,
  Periwinkle,
  Orange,
  Mint,
  Aubergine,
  Tangerine,
  Sky,
  Purple,
  Yellow,
  Aqua,
  Violet,
  BrightnessUp,
  BrightnessDown,
  Fire,
  Lightning,
  Confetti,
  Pacifica,
};

enum class LedMode {
  Solid,
  Fire,
  Lightning,
  Confetti,
  Pacifica,
};

struct LabeledIrCommand {
  decode_type_t protocol;
  uint16_t address;
  uint16_t command;
  const char *label;
  CommandAction action;
};

struct AssumedIrLabel {
  uint16_t command;
  const char *label;
};

const AssumedIrLabel COMMON_24_KEY_LABELS[] = {
    {0x17, "brightness up"},
    {0x16, "brightness down"},
    {0x15, "off"},
    {0x14, "on"},
    {0x13, "red"},
    {0x12, "green"},
    {0x11, "blue"},
    {0x10, "white"},
    {0x0F, "scarlet"},
    {0x0E, "light green"},
    {0x0D, "periwinkle"},
    {0x0C, "flash"},
    {0x0B, "orange"},
    {0x0A, "mint"},
    {0x09, "aubergine"},
    {0x08, "strobe"},
    {0x07, "tangerine"},
    {0x06, "sky"},
    {0x05, "purple"},
    {0x04, "fade"},
    {0x03, "yellow"},
    {0x02, "aqua"},
    {0x01, "violet"},
    {0x00, "smooth"},
};

const LabeledIrCommand COMMANDS[] = {
    {NEC, 0xEF00, 0x17, "brightness up", CommandAction::BrightnessUp},
    {NEC, 0xEF00, 0x16, "brightness down", CommandAction::BrightnessDown},
    {NEC, 0xEF00, 0x15, "off", CommandAction::PowerOff},
    {NEC, 0xEF00, 0x14, "on", CommandAction::PowerOn},
    {NEC, 0xEF00, 0x13, "red", CommandAction::Red},
    {NEC, 0xEF00, 0x12, "green", CommandAction::Green},
    {NEC, 0xEF00, 0x11, "blue", CommandAction::Blue},
    {NEC, 0xEF00, 0x10, "white", CommandAction::White},
    {NEC, 0xEF00, 0x0F, "scarlet", CommandAction::Scarlet},
    {NEC, 0xEF00, 0x0E, "light green", CommandAction::LightGreen},
    {NEC, 0xEF00, 0x0D, "periwinkle", CommandAction::Periwinkle},
    {NEC, 0xEF00, 0x0C, "flash", CommandAction::Fire},
    {NEC, 0xEF00, 0x0B, "orange", CommandAction::Orange},
    {NEC, 0xEF00, 0x0A, "mint", CommandAction::Mint},
    {NEC, 0xEF00, 0x09, "aubergine", CommandAction::Aubergine},
    {NEC, 0xEF00, 0x08, "strobe", CommandAction::Lightning},
    {NEC, 0xEF00, 0x07, "tangerine", CommandAction::Tangerine},
    {NEC, 0xEF00, 0x06, "sky", CommandAction::Sky},
    {NEC, 0xEF00, 0x05, "purple", CommandAction::Purple},
    {NEC, 0xEF00, 0x04, "fade", CommandAction::Confetti},
    {NEC, 0xEF00, 0x03, "yellow", CommandAction::Yellow},
    {NEC, 0xEF00, 0x02, "aqua", CommandAction::Aqua},
    {NEC, 0xEF00, 0x01, "violet", CommandAction::Violet},
    {NEC, 0xEF00, 0x00, "smooth", CommandAction::Pacifica},
};

CRGB leds[LED_COUNT];

bool stripEnabled = true;
uint8_t stripBrightness = STARTING_BRIGHTNESS;
CRGB currentColor = CRGB(0, 0, 32);
CRGB previousColor = CRGB(0, 32, 32);
CRGB lightningBaseColor = currentColor;
uint8_t lightningBaseBrightness = STARTING_BRIGHTNESS;
uint8_t lightningIntensity = STARTING_BRIGHTNESS;
CRGB pacificaColorA = previousColor;
CRGB pacificaColorB = currentColor;
CRGBPalette16 pacificaPalette1;
CRGBPalette16 pacificaPalette2;
CRGBPalette16 pacificaPalette3;
LedMode ledMode = LedMode::Solid;
unsigned long commandFlashStartedAt = 0;
unsigned long lastFireFrameAt = 0;
unsigned long lastConfettiFrameAt = 0;
unsigned long lastPacificaFrameAt = 0;
unsigned long lastLightningFrameAt = 0;
unsigned long nextLightningAt = 0;
uint8_t lightningFramesRemaining = 0;
const LabeledIrCommand *lastHandledCommand = nullptr;

const LabeledIrCommand *findCommand(const IRData &data);
const char *findAssumedLabel(uint16_t command);
void printIrData(const IRData &data);
void handleCommand(const LabeledIrCommand &command);
bool shouldHandleRepeatCommand(const LabeledIrCommand &command);
void setSolidColor(const CRGB &color);
void showCurrentSolidColor();
void setPower(bool enabled);
void flashCommandReceived();
void updateCommandFlash();
void updateLedMode();
void runFire2012Frame();
void runLightningFrame();
void runConfettiFrame();
void runPacificaFrame();
CRGB getLightningBaseColor();
void setPacificaSeedColors();
CRGB scaledColor(const CRGB &color, uint8_t scale);
void pacificaOneLayer(const CRGBPalette16 &palette, uint16_t cistart, uint16_t wavescale,
                     uint8_t bri, uint16_t ioff);
void pacificaAddWhitecaps();
void pacificaDeepenColors();
bool showLedsWhenIrIdle();

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  Serial.println(F("Selenite IR command dispatcher starting"));
  Serial.print(F("IR receiver pin: D"));
  Serial.println(IR_RECEIVE_PIN);

  FastLED.addLeds<WS2812B, LED_STRIP_PIN, GRB>(leds, LED_COUNT);
  FastLED.setBrightness(stripBrightness);
  showCurrentSolidColor();

  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
  Serial.println(F("Ready"));
}

void loop() {
  if (IrReceiver.decode()) {
    const IRData &data = IrReceiver.decodedIRData;
    bool isRepeat = data.flags & IRDATA_FLAGS_IS_REPEAT;
    const LabeledIrCommand *command = isRepeat ? lastHandledCommand : findCommand(data);

    printIrData(data);

    if (command == nullptr) {
      Serial.println(F("label=<unmapped> action=<none>"));
      flashCommandReceived();
    } else if (isRepeat && !shouldHandleRepeatCommand(*command)) {
      Serial.print(F("label="));
      Serial.print(command->label);
      Serial.println(F(" repeat ignored"));
    } else {
      Serial.print(F("label="));
      Serial.print(command->label);
      Serial.print(F(" action="));
      Serial.println(static_cast<int>(command->action));
      handleCommand(*command);
      lastHandledCommand = command;
    }

    IrReceiver.resume();
  }

  updateCommandFlash();
  updateLedMode();
}

const LabeledIrCommand *findCommand(const IRData &data) {
  for (uint8_t index = 0; index < sizeof(COMMANDS) / sizeof(COMMANDS[0]); index++) {
    const LabeledIrCommand &candidate = COMMANDS[index];

    if (candidate.protocol == data.protocol && candidate.address == data.address &&
        candidate.command == data.command) {
      return &candidate;
    }
  }

  return nullptr;
}

void printIrData(const IRData &data) {
  Serial.print(F("protocol="));
  Serial.print(getProtocolString(data.protocol));

  Serial.print(F(" address=0x"));
  Serial.print(data.address, HEX);

  Serial.print(F(" command=0x"));
  Serial.print(data.command, HEX);

  Serial.print(F(" assumed=\""));
  Serial.print(findAssumedLabel(data.command));
  Serial.print(F("\""));

  Serial.print(F(" raw=0x"));
  Serial.print(data.decodedRawData, HEX);

  if (data.flags & IRDATA_FLAGS_IS_REPEAT) {
    Serial.print(F(" repeat"));
  }

  Serial.println();
}

const char *findAssumedLabel(uint16_t command) {
  for (uint8_t index = 0; index < sizeof(COMMON_24_KEY_LABELS) / sizeof(COMMON_24_KEY_LABELS[0]);
       index++) {
    const AssumedIrLabel &candidate = COMMON_24_KEY_LABELS[index];

    if (candidate.command == command) {
      return candidate.label;
    }
  }

  return "unknown";
}

void handleCommand(const LabeledIrCommand &command) {
  switch (command.action) {
    case CommandAction::PowerOn:
      setPower(true);
      break;

    case CommandAction::PowerOff:
      setPower(false);
      break;

    case CommandAction::Red:
      setSolidColor(CRGB(255, 0, 0));
      break;

    case CommandAction::Green:
      setSolidColor(CRGB(0, 255, 0));
      break;

    case CommandAction::Blue:
      setSolidColor(CRGB(0, 0, 255));
      break;

    case CommandAction::White:
      setSolidColor(CRGB(255, 255, 255));
      break;

    case CommandAction::Scarlet:
      setSolidColor(CRGB(255, 24, 0));
      break;

    case CommandAction::LightGreen:
      setSolidColor(CRGB(96, 255, 0));
      break;

    case CommandAction::Periwinkle:
      setSolidColor(CRGB(80, 80, 255));
      break;

    case CommandAction::Orange:
      setSolidColor(CRGB(255, 80, 0));
      break;

    case CommandAction::Mint:
      setSolidColor(CRGB(0, 255, 96));
      break;

    case CommandAction::Aubergine:
      setSolidColor(CRGB(96, 0, 80));
      break;

    case CommandAction::Tangerine:
      setSolidColor(CRGB(255, 144, 0));
      break;

    case CommandAction::Sky:
      setSolidColor(CRGB(0, 144, 255));
      break;

    case CommandAction::Purple:
      setSolidColor(CRGB(128, 0, 255));
      break;

    case CommandAction::Yellow:
      setSolidColor(CRGB(255, 220, 0));
      break;

    case CommandAction::Aqua:
      setSolidColor(CRGB(0, 220, 255));
      break;

    case CommandAction::Violet:
      setSolidColor(CRGB(180, 0, 255));
      break;

    case CommandAction::BrightnessUp:
      if (ledMode == LedMode::Lightning) {
        lightningIntensity = lightningIntensity > 239 ? 255 : lightningIntensity + 16;
        nextLightningAt = 0;
      } else {
        stripBrightness = stripBrightness > 239 ? 255 : stripBrightness + 16;
        FastLED.setBrightness(stripBrightness);
      }
      showLedsWhenIrIdle();
      break;

    case CommandAction::BrightnessDown:
      if (ledMode == LedMode::Lightning) {
        lightningIntensity = lightningIntensity > 16 ? lightningIntensity - 16 : 1;
        nextLightningAt = 0;
      } else {
        stripBrightness = stripBrightness > 16 ? stripBrightness - 16 : 1;
        FastLED.setBrightness(stripBrightness);
      }
      showLedsWhenIrIdle();
      break;

    case CommandAction::Fire:
      stripEnabled = true;
      ledMode = LedMode::Fire;
      FastLED.setBrightness(stripBrightness);
      lastFireFrameAt = 0;
      break;

    case CommandAction::Lightning:
      stripEnabled = true;
      ledMode = LedMode::Lightning;
      lightningBaseColor = currentColor;
      lightningBaseBrightness = stripBrightness;
      lightningIntensity = stripBrightness;
      nextLightningAt = 0;
      lightningFramesRemaining = 0;
      FastLED.setBrightness(255);
      fill_solid(leds, LED_COUNT, getLightningBaseColor());
      showLedsWhenIrIdle();
      break;

    case CommandAction::Confetti:
      stripEnabled = true;
      ledMode = LedMode::Confetti;
      FastLED.setBrightness(stripBrightness);
      lastConfettiFrameAt = 0;
      fill_solid(leds, LED_COUNT, CRGB::Black);
      showLedsWhenIrIdle();
      break;

    case CommandAction::Pacifica:
      stripEnabled = true;
      ledMode = LedMode::Pacifica;
      FastLED.setBrightness(stripBrightness);
      pacificaColorA = previousColor;
      pacificaColorB = currentColor;
      setPacificaSeedColors();
      lastPacificaFrameAt = 0;
      break;
  }

  flashCommandReceived();
}

bool shouldHandleRepeatCommand(const LabeledIrCommand &command) {
  return command.action == CommandAction::BrightnessUp ||
         command.action == CommandAction::BrightnessDown;
}

void setSolidColor(const CRGB &color) {
  if (color != currentColor) {
    previousColor = currentColor;
  }
  currentColor = color;
  stripEnabled = true;
  ledMode = LedMode::Solid;
  FastLED.setBrightness(stripBrightness);
  showCurrentSolidColor();
}

void showCurrentSolidColor() {
  if (!stripEnabled) {
    fill_solid(leds, LED_COUNT, CRGB::Black);
  } else {
    fill_solid(leds, LED_COUNT, currentColor);
  }

  showLedsWhenIrIdle();
}

void setPower(bool enabled) {
  stripEnabled = enabled;
  ledMode = LedMode::Solid;
  FastLED.setBrightness(stripBrightness);
  showCurrentSolidColor();
}

void flashCommandReceived() {
  digitalWrite(LED_BUILTIN, HIGH);
  commandFlashStartedAt = millis();
}

void updateCommandFlash() {
  if (commandFlashStartedAt == 0) {
    return;
  }

  if (millis() - commandFlashStartedAt < COMMAND_FLASH_MS) {
    return;
  }

  commandFlashStartedAt = 0;
  digitalWrite(LED_BUILTIN, LOW);
}

void updateLedMode() {
  if (!stripEnabled) {
    return;
  }

  const unsigned long now = millis();

  switch (ledMode) {
    case LedMode::Solid:
      return;

    case LedMode::Fire:
      if (now - lastFireFrameAt >= 1000UL / FIRE_FRAMES_PER_SECOND) {
        lastFireFrameAt = now;
        runFire2012Frame();
      }
      return;

    case LedMode::Lightning:
      if (now - lastLightningFrameAt >= 1000UL / LIGHTNING_FRAMES_PER_SECOND) {
        lastLightningFrameAt = now;
        runLightningFrame();
      }
      return;

    case LedMode::Confetti:
      if (now - lastConfettiFrameAt >= 1000UL / CONFETTI_FRAMES_PER_SECOND) {
        lastConfettiFrameAt = now;
        runConfettiFrame();
      }
      return;

    case LedMode::Pacifica:
      if (now - lastPacificaFrameAt >= 1000UL / PACIFICA_FRAMES_PER_SECOND) {
        lastPacificaFrameAt = now;
        runPacificaFrame();
      }
      return;
  }
}

void runFire2012Frame() {
  static uint8_t heat[LED_COUNT];

  random16_add_entropy(random16());

  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    heat[pixel] = qsub8(heat[pixel], random8(0, ((FIRE_COOLING * 10) / LED_COUNT) + 2));
  }

  for (int pixel = LED_COUNT - 1; pixel >= 2; pixel--) {
    heat[pixel] = (heat[pixel - 1] + heat[pixel - 2] + heat[pixel - 2]) / 3;
  }

  if (random8() < FIRE_SPARKING) {
    const uint8_t sparkRange = LED_COUNT < 7 ? LED_COUNT : 7;
    uint8_t spark = random8(sparkRange);
    heat[spark] = qadd8(heat[spark], random8(160, 255));
  }

  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    leds[pixel] = HeatColor(heat[pixel]);
  }

  showLedsWhenIrIdle();
}

void runLightningFrame() {
  const unsigned long now = millis();
  const uint16_t minLightningDelay = map(lightningIntensity, 1, 255, 1100, 180);
  const uint16_t maxLightningDelay = map(lightningIntensity, 1, 255, 2600, 700);
  const uint8_t twinkleBrightness = map(lightningIntensity, 1, 255, 24, 120);
  const uint8_t secondTwinkleChance = map(lightningIntensity, 1, 255, 16, 160);
  const uint8_t minTwinkleFrames = map(lightningIntensity, 1, 255, 2, 3);
  const uint8_t maxTwinkleFrames = map(lightningIntensity, 1, 255, 3, 6);
  const CRGB baseColor = getLightningBaseColor();

  if (lightningFramesRemaining == 0) {
    fill_solid(leds, LED_COUNT, baseColor);

    if (now < nextLightningAt) {
      showLedsWhenIrIdle();
      return;
    }

    lightningFramesRemaining = random8(minTwinkleFrames, maxTwinkleFrames + 1);
    nextLightningAt = now + random16(minLightningDelay, maxLightningDelay);
  }

  if (lightningFramesRemaining % 2 == 0) {
    fill_solid(leds, LED_COUNT, baseColor);
    uint8_t twinkleCount = random8() < secondTwinkleChance ? 2 : 1;
    for (uint8_t sparkle = 0; sparkle < twinkleCount; sparkle++) {
      uint8_t pixel = random8(LED_COUNT);
      leds[pixel] += CRGB(twinkleBrightness, twinkleBrightness, twinkleBrightness);
    }
  } else {
    fill_solid(leds, LED_COUNT, baseColor);
  }

  lightningFramesRemaining--;
  showLedsWhenIrIdle();
}

CRGB getLightningBaseColor() {
  CRGB baseColor = lightningBaseColor;
  baseColor.nscale8_video(lightningBaseBrightness);
  return baseColor;
}

void runConfettiFrame() {
  static uint8_t hue = 0;
  static uint8_t pulse = 0;
  static int8_t pulseDelta = 2;
  static uint8_t activePixel = 0;
  static uint8_t secondaryPixel = LED_COUNT / 2;
  static uint8_t framesUntilMove = 0;

  fadeToBlackBy(leds, LED_COUNT, 10);

  if (framesUntilMove == 0) {
    activePixel = random8(LED_COUNT);
    secondaryPixel = random8(LED_COUNT);
    framesUntilMove = random8(18, 42);
  } else {
    framesUntilMove--;
  }

  int16_t nextPulse = pulse + pulseDelta;

  if (nextPulse >= 255) {
    pulse = 255;
    pulseDelta = -2;
  } else if (nextPulse <= 0) {
    pulse = 0;
    pulseDelta = 2;
    hue += random8(8, 24);
  } else {
    pulse = nextPulse;
  }

  uint8_t primaryBrightness = ease8InOutCubic(pulse);
  uint8_t secondaryBrightness = scale8(primaryBrightness, 120);
  leds[activePixel] += CHSV(hue, 180, primaryBrightness);
  leds[secondaryPixel] += CHSV(hue + 24, 160, secondaryBrightness);
  showLedsWhenIrIdle();
}

void runPacificaFrame() {
  static uint16_t sCIStart1 = 0;
  static uint16_t sCIStart2 = 0;
  static uint16_t sCIStart3 = 0;
  static uint16_t sCIStart4 = 0;
  static uint32_t sLastMillis = 0;

  uint32_t now = millis();
  uint32_t deltams = now - sLastMillis;
  sLastMillis = now;

  uint16_t speedfactor1 = beatsin16(3, 179, 269);
  uint16_t speedfactor2 = beatsin16(4, 179, 269);
  uint32_t deltams1 = (deltams * speedfactor1) / 256;
  uint32_t deltams2 = (deltams * speedfactor2) / 256;
  uint32_t deltams21 = (deltams1 + deltams2) / 2;

  sCIStart1 += (deltams1 * beatsin88(1011, 10, 13));
  sCIStart2 -= (deltams21 * beatsin88(777, 8, 11));
  sCIStart3 -= (deltams1 * beatsin88(501, 5, 7));
  sCIStart4 -= (deltams2 * beatsin88(257, 4, 6));

  fill_solid(leds, LED_COUNT, scaledColor(blend(pacificaColorA, pacificaColorB, 128), 18));
  pacificaOneLayer(pacificaPalette1, sCIStart1, beatsin16(3, 11 * 256, 14 * 256),
                   beatsin8(10, 70, 130), -beat16(301));
  pacificaOneLayer(pacificaPalette2, sCIStart2, beatsin16(4, 6 * 256, 9 * 256),
                   beatsin8(17, 40, 80), beat16(401));
  pacificaOneLayer(pacificaPalette3, sCIStart3, 6 * 256, beatsin8(9, 10, 38), -beat16(503));
  pacificaOneLayer(pacificaPalette3, sCIStart4, 5 * 256, beatsin8(8, 10, 28), beat16(601));
  pacificaAddWhitecaps();
  pacificaDeepenColors();
  showLedsWhenIrIdle();
}

void setPacificaSeedColors() {
  pacificaPalette1 = CRGBPalette16(
      scaledColor(pacificaColorA, 18),
      scaledColor(blend(pacificaColorA, pacificaColorB, 64), 60),
      scaledColor(blend(pacificaColorA, pacificaColorB, 128), 110),
      scaledColor(pacificaColorB, 170));

  pacificaPalette2 = CRGBPalette16(
      scaledColor(pacificaColorB, 18),
      scaledColor(blend(pacificaColorB, pacificaColorA, 64), 60),
      scaledColor(blend(pacificaColorB, pacificaColorA, 128), 110),
      scaledColor(pacificaColorA, 170));

  pacificaPalette3 = CRGBPalette16(
      scaledColor(blend(pacificaColorA, pacificaColorB, 96), 14),
      scaledColor(blend(pacificaColorA, pacificaColorB, 128), 42),
      scaledColor(blend(pacificaColorA, pacificaColorB, 160), 78),
      scaledColor(blend(pacificaColorA, pacificaColorB, 192), 130));
}

CRGB scaledColor(const CRGB &color, uint8_t scale) {
  CRGB result = color;
  result.nscale8_video(scale);
  return result;
}

void pacificaOneLayer(const CRGBPalette16 &palette, uint16_t cistart, uint16_t wavescale,
                     uint8_t bri, uint16_t ioff) {
  uint16_t ci = cistart;
  uint16_t waveangle = ioff;
  uint16_t wavescaleHalf = (wavescale / 2) + 20;

  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    waveangle += 250;
    uint16_t s16 = sin16(waveangle) + 32768;
    uint16_t cs = scale16(s16, wavescaleHalf) + wavescaleHalf;
    ci += cs;
    uint16_t sindex16 = sin16(ci) + 32768;
    uint8_t sindex8 = scale16(sindex16, 240);
    leds[pixel] += ColorFromPalette(palette, sindex8, bri, LINEARBLEND);
  }
}

void pacificaAddWhitecaps() {
  uint8_t basethreshold = beatsin8(9, 55, 65);
  uint8_t wave = beat8(7);

  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    uint8_t threshold = scale8(sin8(wave), 20) + basethreshold;
    wave += 7;
    uint8_t light = leds[pixel].getAverageLight();
    if (light > threshold) {
      uint8_t overage = light - threshold;
      uint8_t overage2 = qadd8(overage, overage);
      leds[pixel] += CRGB(overage, overage2, qadd8(overage2, overage2));
    }
  }
}

void pacificaDeepenColors() {
  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    leds[pixel].nscale8_video(220);
    leds[pixel] |= scaledColor(blend(pacificaColorA, pacificaColorB, 128), 10);
  }
}

bool showLedsWhenIrIdle() {
  if (!IrReceiver.isIdle()) {
    return false;
  }

  FastLED.show();
  return true;
}

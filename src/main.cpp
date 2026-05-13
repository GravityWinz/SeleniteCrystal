#include <Arduino.h>
#include <FastLED.h>
#include <IRremote.hpp>

const uint8_t LED_STRIP_PIN = 2;
const uint8_t IR_RECEIVE_PIN = 5;
const uint16_t LED_COUNT = 30;
const uint8_t STARTING_BRIGHTNESS = 32;
const unsigned long COMMAND_FLASH_MS = 75;
const uint8_t FIRE_COOLING = 55;
const uint8_t FIRE_SPARKING = 120;
const uint8_t FIRE_FRAMES_PER_SECOND = 20;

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
  RainbowStep,
};

enum class LedMode {
  Solid,
  Fire,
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
    {NEC, 0xEF00, 0x07, "tangerine", CommandAction::Tangerine},
    {NEC, 0xEF00, 0x06, "sky", CommandAction::Sky},
    {NEC, 0xEF00, 0x05, "purple", CommandAction::Purple},
    {NEC, 0xEF00, 0x03, "yellow", CommandAction::Yellow},
    {NEC, 0xEF00, 0x02, "aqua", CommandAction::Aqua},
    {NEC, 0xEF00, 0x01, "violet", CommandAction::Violet},
    {NEC, 0xEF00, 0x00, "smooth", CommandAction::RainbowStep},
};

CRGB leds[LED_COUNT];

bool stripEnabled = true;
uint8_t stripBrightness = STARTING_BRIGHTNESS;
CRGB currentColor = CRGB(0, 0, 32);
LedMode ledMode = LedMode::Solid;
unsigned long commandFlashStartedAt = 0;
unsigned long lastFireFrameAt = 0;

const LabeledIrCommand *findCommand(const IRData &data);
const char *findAssumedLabel(uint16_t command);
void printIrData(const IRData &data);
void handleCommand(const LabeledIrCommand &command);
void setSolidColor(const CRGB &color);
void showCurrentSolidColor();
void setPower(bool enabled);
void flashCommandReceived();
void updateCommandFlash();
void updateLedMode();
void showRainbowStep();
void runFire2012Frame();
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
    const LabeledIrCommand *command = findCommand(data);

    printIrData(data);

    if (command == nullptr) {
      Serial.println(F("label=<unmapped> action=<none>"));
      flashCommandReceived();
    } else {
      Serial.print(F("label="));
      Serial.print(command->label);
      Serial.print(F(" action="));
      Serial.println(static_cast<int>(command->action));
      handleCommand(*command);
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
      stripBrightness = stripBrightness > 239 ? 255 : stripBrightness + 16;
      FastLED.setBrightness(stripBrightness);
      showLedsWhenIrIdle();
      break;

    case CommandAction::BrightnessDown:
      stripBrightness = stripBrightness > 16 ? stripBrightness - 16 : 1;
      FastLED.setBrightness(stripBrightness);
      showLedsWhenIrIdle();
      break;

    case CommandAction::Fire:
      stripEnabled = true;
      ledMode = LedMode::Fire;
      lastFireFrameAt = 0;
      break;

    case CommandAction::RainbowStep:
      stripEnabled = true;
      showRainbowStep();
      break;
  }

  flashCommandReceived();
}

void setSolidColor(const CRGB &color) {
  currentColor = color;
  stripEnabled = true;
  ledMode = LedMode::Solid;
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
  if (!stripEnabled || ledMode != LedMode::Fire) {
    return;
  }

  const unsigned long now = millis();
  const unsigned long frameDelay = 1000UL / FIRE_FRAMES_PER_SECOND;

  if (now - lastFireFrameAt < frameDelay) {
    return;
  }

  lastFireFrameAt = now;
  runFire2012Frame();
}

void showRainbowStep() {
  static uint16_t hue = 0;

  ledMode = LedMode::Solid;
  for (uint16_t pixel = 0; pixel < LED_COUNT; pixel++) {
    uint16_t pixelHue = hue + (pixel * 65536UL / LED_COUNT);
    leds[pixel] = CHSV(pixelHue >> 8, 255, 255);
  }

  showLedsWhenIrIdle();
  currentColor = CHSV(hue >> 8, 255, 255);
  hue += 4096;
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

bool showLedsWhenIrIdle() {
  if (!IrReceiver.isIdle()) {
    return false;
  }

  FastLED.show();
  return true;
}

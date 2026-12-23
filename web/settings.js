// The settings block that the firmware reads from the "config" partition.
// Limits match tools/config.py and src/settings_parse.c.

export const CONFIG_ADDRESS = 0x710000;
export const CONFIG_SIZE = 4096;

export class SettingsError extends Error {
  constructor(field, message) {
    super(message);
    this.field = field;
  }
}

const bytes = (text) => new TextEncoder().encode(text);

function crc32(data) {
  let crc = 0xffffffff;
  for (const byte of data) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++) crc = (crc >>> 1) ^ (crc & 1 ? 0xedb88320 : 0);
  }
  return ~crc >>> 0;
}

function integer(values, field, minimum, maximum) {
  const text = String(values[field]).trim();
  const value = Number(text);
  if (!/^\d+$/.test(text) || value < minimum || value > maximum) {
    throw new SettingsError(field, `Введите целое число от ${minimum} до ${maximum}`);
  }
  return value;
}

function number(values, field, minimum, maximum) {
  const text = String(values[field]).trim();
  const value = Number(text);
  if (text === "" || !Number.isFinite(value) || value < minimum || value > maximum) {
    throw new SettingsError(field, `Введите число от ${minimum} до ${maximum}`);
  }
  return value;
}

/** Validates the form values and returns the object stored on the board. */
export function parseSettings(values) {
  const ssidLength = bytes(values.ssid).length;
  if (ssidLength < 1 || ssidLength > 32 || values.ssid.includes("\0")) {
    throw new SettingsError("ssid", "Введите имя сети, не длиннее 32 байт (16 русских букв)");
  }
  if (!/^([\x20-\x7e]{8,63}|[0-9a-f]{64})?$/i.test(values.password)) {
    throw new SettingsError(
      "password",
      "От 8 до 63 латинских символов. Для открытой сети оставьте поле пустым",
    );
  }
  if (!["24h", "12h"].includes(values.format)) {
    throw new SettingsError("format", "Выберите формат времени");
  }
  if (!["ru_RU", "uk_UA", "en_US"].includes(values.locale)) {
    throw new SettingsError("locale", "Выберите язык");
  }
  if (!["digital", "analog", "calendar", "poster", "terminal"].includes(values.face)) {
    throw new SettingsError("face", "Выберите циферблат");
  }
  return {
    ssid: values.ssid,
    password: values.password,
    format: values.format,
    locale: values.locale,
    face: values.face,
    brightness: integer(values, "brightness", 0, 100),
    latitude: number(values, "latitude", -90, 90),
    longitude: number(values, "longitude", -180, 180),
  };
}

/** Encodes "CLOCKCF1", length, CRC-32 and JSON, padded to one flash sector. */
export function encodeSettings(settings) {
  const json = bytes(JSON.stringify(settings));
  const block = new Uint8Array(CONFIG_SIZE).fill(0xff);
  if (json.length > CONFIG_SIZE - 16) throw new Error("Settings do not fit");
  const view = new DataView(block.buffer);
  block.set(bytes("CLOCKCF1"));
  view.setUint32(8, json.length, true);
  view.setUint32(12, crc32(json), true);
  block.set(json, 16);
  return block;
}

import assert from "node:assert/strict";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import test from "node:test";
import { CONFIG_ADDRESS, CONFIG_SIZE, encodeSettings, parseSettings, SettingsError } from "../settings.js";

const form = {
  ssid: "Дача 2", password: "correct horse", format: "24h", locale: "ru_RU",
  face: "digital", brightness: "80", latitude: "50.45", longitude: "30.523",
};

test("valid form values become the settings block", () => {
  const settings = parseSettings(form);
  assert.equal(settings.brightness, 80);
  assert.equal(settings.latitude, 50.45);
  const block = encodeSettings(settings);
  assert.equal(block.length, CONFIG_SIZE);
  // The native C test reads this file, so both sides agree on the format.
  mkdirSync(new URL("../../.pio/native/", import.meta.url), { recursive: true });
  writeFileSync(new URL("../../.pio/native/settings.bin", import.meta.url), block);
});

test("address and size match partitions.csv", () => {
  const table = readFileSync(new URL("../../partitions.csv", import.meta.url), "utf8");
  const row = table.split("\n").find((line) => line.startsWith("config,")).split(",");
  assert.equal(Number(row[3]), CONFIG_ADDRESS);
  assert.equal(Number(row[4]), CONFIG_SIZE);
});

test("invalid values name their field", () => {
  const cases = [
    ["ssid", ""], ["ssid", "я".repeat(17)], ["password", "short"], ["password", "пароль-пароль"],
    ["format", "25h"], ["locale", "xx_XX"], ["face", "dial"], ["brightness", "101"],
    ["brightness", "25.5"], ["brightness", ""], ["latitude", "91"], ["longitude", "-181"],
    ["latitude", "abc"],
  ];
  for (const [field, value] of cases) {
    assert.throws(
      () => parseSettings({ ...form, [field]: value }),
      (error) => error instanceof SettingsError && error.field === field,
      `${field}=${value}`,
    );
  }
  assert.equal(parseSettings({ ...form, password: "" }).password, "");
});

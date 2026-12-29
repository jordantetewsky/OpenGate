// SPDX-License-Identifier: MIT
#pragma once

namespace Unbound {
// Starter palette in the same format as a saved Color Manager palette.
inline constexpr char shippedColorPalette[] = R"palette(
{
  "schema": "com.cinewaltz.opengate.palette-design.v2",
  "categories": [
    {"id": "custom", "name": "OpenGate Solid Colors"},
    {"id": "1b9eb254-94a9-499b-a4ed-acdde518c491", "name": "OpenGate Gradients"}
  ],
  "presets": [
    {
      "id": "red",
      "name": "Red",
      "category": "custom",
      "hex": "#b90202",
      "opacity": 100,
      "finish": "grain",
      "finishStrength": 100,
      "angle": 90
    },
    {
      "id": "eb3b1051-144f-44f8-b941-3eb6c0ba11e6",
      "name": "Honey",
      "category": "custom",
      "hex": "#fff09e",
      "opacity": 100,
      "finish": "grain",
      "finishStrength": 100,
      "angle": 90
    },
    {
      "id": "9e1fc4a0-90f7-460e-aa40-5071b3570ed9",
      "name": "Sea Blue",
      "category": "custom",
      "hex": "#286a74",
      "opacity": 100,
      "finish": "stipple-coarse",
      "finishStrength": 100,
      "angle": 90
    },
    {
      "id": "1c1ccd97-b20e-43a0-a822-0b6a2d26bc90",
      "name": "Dark purple",
      "category": "custom",
      "hex": "#44004b",
      "opacity": 100,
      "finish": "grain",
      "finishStrength": 40,
      "angle": 90
    },
    {
      "id": "5b17cc6b-f854-4dd1-b067-c1ea513175cb",
      "name": "Bubble Gum",
      "category": "custom",
      "hex": "#803d5f",
      "opacity": 100,
      "finish": "stipple-coarse",
      "finishStrength": 100,
      "angle": 90
    },
    {
      "id": "d9dda3d0-6a33-452f-9f0f-9d7663d1ed74",
      "name": "Willow Forest",
      "category": "custom",
      "hex": "#86b583",
      "opacity": 100,
      "finish": "brushed-coarse",
      "finishStrength": 100,
      "angle": 90,
      "textureScale": 25
    },
    {
      "id": "c0e4fb95-991f-40e1-a83f-3e5924b707f8",
      "name": "Pastel Gradient",
      "category": "1b9eb254-94a9-499b-a4ed-acdde518c491",
      "hex": "#ff2020",
      "opacity": 100,
      "finish": "grain",
      "finishStrength": 100,
      "angle": 90,
      "end": "#4be1ff",
      "stops": [
        {"hex": "#ff2020", "id": "3d874e23-62bf-47f5-8076-0445d6359e25", "opacity": 100, "position": 0},
        {"hex": "#fffb86", "id": "6d59aa1c-7e45-4be8-bf2c-6b4aa0226cb8", "opacity": 100, "position": 51},
        {"hex": "#4be1ff", "id": "950aa8ef-2cbe-4907-9db3-9169b19d999e", "opacity": 100, "position": 100}
      ]
    },
    {
      "id": "43ceeaac-db27-4c34-880b-82b2be58af2e",
      "name": "Funhouse",
      "category": "1b9eb254-94a9-499b-a4ed-acdde518c491",
      "hex": "#ffa200",
      "opacity": 100,
      "finish": "stipple-coarse",
      "finishStrength": 45,
      "angle": 90,
      "end": "#ff00c8",
      "stops": [
        {"hex": "#ffa200", "id": "37ea61c2-1b53-45aa-b91f-b0b3c92af47b", "opacity": 100, "position": 0},
        {"hex": "#83a4ff", "id": "9ea5056a-4a6c-4c78-8b13-cb8466c6ee4e", "opacity": 100, "position": 50},
        {"hex": "#ff00c8", "id": "a594d588-4dfb-4117-a1e2-480849bace89", "opacity": 100, "position": 100}
      ]
    },
    {
      "id": "18ec5e65-aff1-4245-9393-93b1eadb046c",
      "name": "RAINBOW",
      "category": "1b9eb254-94a9-499b-a4ed-acdde518c491",
      "hex": "#ff0000",
      "opacity": 100,
      "finish": "grain",
      "finishStrength": 100,
      "angle": 90,
      "end": "#ff0073",
      "stops": [
        {"hex": "#ff0000", "id": "53825813-4ad4-43d3-8966-5177b94a537e", "opacity": 100, "position": 0},
        {"hex": "#bfa835", "id": "b85d0ff1-52d8-48c5-93cc-0c743becaffa", "opacity": 100, "position": 25},
        {"hex": "#8000ff", "id": "d4cbb724-747d-4c4a-8e4f-d6583ee81eaa", "opacity": 100, "position": 50},
        {"hex": "#40bfa6", "id": "31292a10-2de2-4466-b196-11d91c9a48a8", "opacity": 100, "position": 75},
        {"hex": "#ff0073", "id": "5baa87db-ed29-4a6e-946f-d4c7a7633d8b", "opacity": 100, "position": 100}
      ]
    },
    {
      "id": "c7028822-4acd-4849-9ef9-3a492ba599a0",
      "name": "Blue Marble Cake",
      "category": "1b9eb254-94a9-499b-a4ed-acdde518c491",
      "hex": "#ececec",
      "opacity": 100,
      "finish": "grain-medium",
      "finishStrength": 100,
      "angle": 90,
      "end": "#0affce",
      "stops": [
        {"hex": "#ececec", "id": "543c2019-95a2-492e-8f6b-0daf077f1b34", "opacity": 100, "position": 0},
        {"hex": "#0a4848", "id": "ce3c18f5-45a5-4cbe-81af-5fa204d22ea9", "opacity": 100, "position": 50},
        {"hex": "#0affce", "id": "106be53e-1d45-46b4-afe4-0adcac76902b", "opacity": 100, "position": 100}
      ]
    }
  ]
}
)palette";
} // namespace Unbound

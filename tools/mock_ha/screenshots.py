"""Write the screenshots of the README to docs/images, with English names.

Build the simulator first, then: uv run python screenshots.py
"""

import shutil

from mock_ha import MockHomeAssistant
from tests.test_simulator import ROOT, SHOTS, simulate

IMAGES = ROOT / "docs/images"
NAMES = {
    "light.living_room": "Ceiling light",
    "light.bed": "Bed light",
    "climate.living_room": "Heating",
    "binary_sensor.window": "Window",
    "sensor.temperature": "Kitchen",
    "sensor.humidity": "Humidity",
    "sensor.ram": "Memory",
    "sensor.disk": "Disk",
    "light.strip": "LED strip",
}
TITLES = {
    "Räume": "Rooms",
    "Zimmer": "Rooms",
    "Wohnzimmer": "Living room",
    "Deckenlicht": "Ceiling light",
    "Systeme": "Systems",
    "Steuerung": "Controls",
    "Wochenplan": "Weekly schedule",
    "Karte": "Map",
    "Messwerte": "Sensors",
    "Verlauf": "History",
}


def translate(value: object) -> object:
    """Replace the German titles in a dashboard."""
    if isinstance(value, dict):
        return {key: translate(item) for key, item in value.items()}
    if isinstance(value, list):
        return [translate(item) for item in value]
    return TITLES.get(value, value) if isinstance(value, str) else value


def english_mock() -> MockHomeAssistant:
    """Return a mock with English names."""
    mock = MockHomeAssistant()
    mock.dashboards = translate(mock.dashboards)
    for entity, name in NAMES.items():
        mock.states[entity]["a"]["friendly_name"] = name
    return mock


def main() -> None:
    """Take all screenshots."""
    simulate(
        english_mock(),
        "dashboard-rooms",
        "see 20.6° / 21.5°",
        *["key down"] * 2,
        "wait 300",
        "shot readme_rooms.ppm",
        *["key down"] * 12,
        "key enter",
        "see Last 24 hours",
        "wait 300",
        "shot readme_graph.ppm",
    )
    simulate(
        english_mock(),
        "dashboard-system",
        "see 23.4 %",
        "wait 300",
        "shot readme_system.ppm",
        "key menu",
        "see Dashboards",
        "wait 300",
        "shot readme_menu.ppm",
    )
    simulate(
        english_mock(),
        "dashboard-controls",
        "see LED strip",
        "key down",
        "key hold",
        "see Brightness",
        "wait 300",
        "shot readme_light.ppm",
    )
    simulate(
        english_mock(),
        "dashboard-rooms",
        "see 20.6° / 21.5°",
        "key menu",
        "see Maintenance",
        *["key down"] * 12,  # To the end, maintenance is the last but one.
        "key up",
        "key enter",
        "see Enter the PIN",
        "type 2468\n",
        "see Updates: 1",
        "wait 300",
        "shot readme_maintenance.ppm",
        pin="2468",
    )
    IMAGES.mkdir(parents=True, exist_ok=True)
    for shot in SHOTS.glob("readme_*.png"):
        shutil.copy(shot, IMAGES / shot.name.removeprefix("readme_"))


if __name__ == "__main__":
    main()

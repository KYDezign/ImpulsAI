const seed = {
  "schema_version": 4,
  "classes": {
    "Asset": null,
    "Storage": "Asset",
    "Tank": "Storage",
    "Installation": "Equipment",
    "Vehicle": "Mobile",
    "Land": "Site",
    "Process": null,
    "Relation": null,
    "Site": "Asset",
    "Equipment": "Asset",
    "Mobile": "Asset"
  },
  "appearance": {
    "color_srgb": "A9B6CB",
    "token": "figma-palette-muted"
  },
  "assets": [
    {
      "id": "sample-tank-a",
      "type": "Tank",
      "diameter_m": 42.0
    },
    {
      "id": "sample-tank-b",
      "type": "Tank",
      "diameter_m": 43.7
    }
  ],
  "source": {
    "file": "AI_NPZ/Data/tanks_final.json",
    "field": "D",
    "rows_zero_based": [
      0,
      1
    ]
  },
  "display": {
    "illustrative_height_m": 12
  },
  "types": {
    "Tank": {
      "label": "Резервуар",
      "w": 42,
      "h": 42,
      "height_m": 12,
      "parent": "Storage",
      "functionId": "stock"
    },
    "Installation": {
      "label": "Установка",
      "w": 28,
      "h": 18,
      "height_m": 8,
      "parent": "Equipment",
      "functionId": "production"
    },
    "Vehicle": {
      "label": "Транспорт",
      "w": 9,
      "h": 3,
      "height_m": 3,
      "parent": "Mobile",
      "functionId": "fleet"
    },
    "Land": {
      "label": "Земля",
      "w": 220,
      "h": 160,
      "height_m": 1,
      "parent": "Site",
      "functionId": "land"
    }
  },
  "objects": [
    {
      "id": "sample-tank-a",
      "type": "Tank",
      "title": "Резервуар 1",
      "lat": 0.0,
      "lon": 0.0,
      "w": 42.0,
      "h": 42.0,
      "source": "Диаметр · tanks_final.json",
      "relation": "",
      "process": "",
      "functionId": "stock",
      "parentId": "sample-Land",
      "editorLabel": "Tank_A"
    },
    {
      "id": "sample-tank-b",
      "type": "Tank",
      "title": "Резервуар 2",
      "lat": 0.0,
      "lon": 0.0004940734062657368,
      "w": 43.7,
      "h": 43.7,
      "source": "Диаметр · tanks_final.json",
      "relation": "",
      "process": "",
      "functionId": "stock",
      "parentId": "sample-Land",
      "editorLabel": "Tank_B"
    },
    {
      "id": "sample-Land",
      "type": "Land",
      "title": "Земля",
      "lat": 0.00013565542155740358,
      "lon": 0.00022457882102988038,
      "w": 220,
      "h": 160,
      "source": "Учебные размеры",
      "relation": "",
      "process": "",
      "functionId": "land",
      "parentId": "",
      "editorLabel": "Site"
    },
    {
      "id": "sample-Installation",
      "type": "Installation",
      "title": "Установка",
      "lat": 0.00047027212806566575,
      "lon": -0.00016169675114151386,
      "w": 28,
      "h": 18,
      "source": "Учебные размеры",
      "relation": "",
      "process": "",
      "functionId": "production",
      "parentId": "sample-Land",
      "editorLabel": "Installation"
    },
    {
      "id": "sample-Vehicle",
      "type": "Vehicle",
      "title": "Транспорт",
      "lat": 0.0002260923692623393,
      "lon": 0.0004940734062657368,
      "w": 9,
      "h": 3,
      "source": "Учебные размеры",
      "relation": "",
      "process": "",
      "functionId": "fleet",
      "parentId": "sample-Land",
      "editorLabel": "Vehicle"
    }
  ],
  "frame": {
    "datum": "WGS84",
    "origin": [
      0,
      0
    ],
    "purpose": "illustrative",
    "extent_m": 5000,
    "axes_ue": [
      "east",
      "south",
      "up"
    ]
  },
  "relations": {
    "associated": {
      "label": "Связан с",
      "source": "Asset",
      "target": "Asset"
    },
    "locatedOn": {
      "label": "Расположен на",
      "source": "Asset",
      "target": "Land"
    },
    "serves": {
      "label": "Обслуживает",
      "source": "Vehicle",
      "target": "Asset"
    }
  },
  "classNames": {
    "Asset": "Актив",
    "Storage": "Хранение",
    "Equipment": "Оборудование",
    "Mobile": "Мобильные активы",
    "Site": "Территория"
  },
  "functions": {
    "company": {
      "label": "Предприятие",
      "parent": null
    },
    "workshop": {
      "parent": "company",
      "label": "Учебная площадка"
    },
    "land": {
      "parent": "workshop",
      "label": "Территория"
    },
    "production": {
      "parent": "workshop",
      "label": "Производство"
    },
    "stock": {
      "parent": "workshop",
      "label": "Хранение"
    },
    "fleet": {
      "parent": "workshop",
      "label": "Логистика"
    }
  },
  "components": {
    "Asset": {
      "position": {
        "datum": "WGS84"
      },
      "geometry": {
        "shape": "box",
        "unit": "m"
      },
      "identity": {
        "key": "id"
      }
    },
    "Storage": {
      "inventory": {
        "unit": "t"
      }
    },
    "Tank": {
      "geometry": {
        "shape": "cylinder"
      }
    },
    "Site": {
      "assembly": {
        "accepts": [
          "Equipment",
          "Storage",
          "Mobile"
        ]
      }
    },
    "Equipment": {
      "assembly": {
        "accepts": [
          "Storage",
          "Equipment"
        ]
      }
    },
    "Mobile": {
      "mobility": {
        "unit": "km/h"
      }
    }
  },
  "oil": {
    "source": "site_regions_2026-07.json",
    "period": "2026-07-01..2026-07-31",
    "regions": 72
  }
};

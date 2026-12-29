#pragma once

constexpr char* CT_id = "id";
constexpr char* CT_names = "names";
constexpr char* CT_desc = "desc";
constexpr char* CT_parents = "parents";
constexpr char* CT_options = "options";
constexpr char* CT_domain = "domain";
constexpr char* CT_type = "type";
constexpr char* CT_default = "default";
constexpr char* CT_range = "range";
constexpr char* CT_required = "required";
constexpr char* CT_min = "min";
constexpr char* CT_max = "max";
constexpr char *cmd_init_config = R"([
    {
        "id": "root",
        "names": [
            "DevCaddy"
        ],
        "desc": "A desktop tookit for developers",
        "parents": []
    },
    {
        "id": "json_root",
        "names": [
            "json"
        ],
        "desc": "Process JSON",
        "parents": [
            "root"
        ]
    },
    {
        "id": "json_format_indent",
        "names": [
            "format",
            "fmt"
        ],
        "desc": "format JSON",
        "parents": [
            "json_root"
        ],
        "options": [
            {
                "id": "input",
                "names": [
                    "-i",
                    "--input"
                ],
                "domain": {
                    "type": "path"
                },
                "required": true
            }
        ]
    },
    {
        "id": "json_format_oneline",
        "names": [
            "oneline"
        ],
        "desc": "oneline JSON",
        "parents": [
            "json_root"
        ],
        "options": [
            {
                "id": "input",
                "names": [
                    "-i",
                    "--input"
                ],
                "domain": {
                    "type": "path"
                },
                "required": true
            }
        ]
    },
    {
        "id": "uuid_root",
        "names": [
            "uuid"
        ],
        "desc": "Process UUID",
        "parents": [
            "root"
        ]
    },
    {
        "id": "uuid_generate",
        "names": [
            "generate",
            "gen",
            "g"
        ],
        "desc": "Process UUID",
        "parents": [
            "uuid_root"
        ],
        "options": [
            {
                "id": "count",
                "names": [
                    "-c",
                    "--count"
                ],
                "domain": {
                    "type": "int",
                    "default": 1,
                    "range": {
                        "min": 1,
                        "max": 10
                    }
                },
                "required": true
            }
        ]
    }
])";
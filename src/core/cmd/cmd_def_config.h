#pragma once

constexpr char* CT_id = "id";
constexpr char* CT_category = "category";
constexpr char* CT_head = "head";
constexpr char* CT_body = "body";

constexpr const char* CT_parent = "parent";

constexpr char* CT_name = "name";
constexpr char* CT_names = "names";
constexpr char* CT_desc = "desc";
constexpr char* CT_parameters = "parameters";

constexpr char* CT_domain = "domain";
constexpr char* CT_type = "type";
constexpr char* CT_default = "default";
constexpr char* CT_range = "range";
constexpr char* CT_required = "required";
constexpr char* CT_require_option = "require_option";
constexpr char* CT_options = "options";
constexpr char* CT_min = "min";
constexpr char* CT_max = "max";

constexpr char *cmd_init_config = R"([
    {
        "id": "root",
        "category": "cmd",
        "head": {
            "parent": null
        },
        "body": {
            "names": [
                "DevCaddy"
            ],
            "desc": "A desktop tookit for developers"
        }
    },
    {
        "id": "json_root",
        "category": "cmd",
        "head": {
            "parent": "root"
        },
        "body": {
            "names": [
                "json"
            ],
            "desc": "Process JSON"
        }
    },
    {
        "id": "json_format_indent",
        "category": "cmd",
        "head": {
            "parent": "json_root"
        },
        "body": {
            "names": [
                "format",
                "fmt"
            ],
            "desc": "format JSON",
            "parameters": [
                {
                    "id": "input",
                    "category": "option",
                    "head": {
                        "required": true
                    },
                    "body": {
                        "names": [
                            "-i",
                            "--input"
                        ],
                        "domain": {
                            "type": "path"
                        }
                    }
                }
            ]
        }
    },
    {
        "id": "json_format_oneline",
        "category": "cmd",
        "head": {
            "parent": "json_root"
        },
        "body": {
            "names": [
                "oneline"
            ],
            "desc": "oneline JSON",
            "parameters": [
                {
                    "id": "input",
                    "category": "option",
                    "head": {
                        "required": true
                    },
                    "body": {
                        "names": [
                            "-i",
                            "--input"
                        ],
                        "domain": {
                            "type": "path"
                        }
                    }
                }
            ]
        }
    },
    {
        "id": "uuid_root",
        "category": "cmd",
        "head": {
            "parent": "root"
        },
        "body": {
            "names": [
                "uuid"
            ],
            "desc": "Process UUID"
        }
    },
    {
        "id": "uuid_generate",
        "category": "cmd",
        "head": {
            "parent": "uuid_root"
        },
        "body": {
            "names": [
                "generate",
                "gen",
                "g"
            ],
            "desc": "Process UUID",
            "parameters": [
                {
                    "id": "count",
                    "category": "option",
                    "head": {
                        "required": true
                    },
                    "body": {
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
                        }
                    }
                }
            ]
        }
    },
    {
        "id": "md5_root",
        "category": "cmd",
        "head": {
            "parent": "root"
        },
        "body": {
            "names": [
                "md5"
            ],
            "desc": "Process MD5"
        }
    },
    {
        "id": "md5_encode",
        "category": "cmd",
        "head": {
            "parent": "md5_root"
        },
        "body": {
            "names": [
                "encode"
            ],
            "desc": "Encode MD5",
            "parameters": [
                {
                    "id": "input",
                    "category": "option_group",
                    "head": {
                        "require_option": 1
                    },
                    "body": {
                        "name": "input",
                        "options": [
                            {
                                "id": "text_input",
                                "category": "option",
                                "head": {
                                },
                                "body": {
                                    "names": [
                                        "-t",
                                        "--text"
                                    ],
                                    "domain": {
                                        "type": "string"
                                    }
                                }
                            },
                            {
                                "id": "file_input",
                                "category": "option",
                                "head": {
                                },
                                "body": {
                                    "names": [
                                        "-f",
                                        "--file"
                                    ],
                                    "domain": {
                                        "type": "path"
                                    }
                                }
                            }
                        ]
                    }
                }
            ]
        }
    }
])";

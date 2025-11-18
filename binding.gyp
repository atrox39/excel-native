{
  "targets": [
    {
      "target_name": "addon",
      "sources": [
        "src/addon.cc"
      ],
      "cflags_cc": [
        "-std=c++17"
      ],
      "include_dirs": [
        "node_modules/node-addon-api"
      ],
      "defines": [
        "NAPI_CPP_EXCEPTIONS"
      ]
    }
  ]
}

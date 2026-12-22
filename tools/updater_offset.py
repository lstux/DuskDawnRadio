# Le programme de mise à jour s'installe dans la partition « updater » (0x10000), pas dans « app ».
Import("env")
env.Replace(ESP32_APP_OFFSET="0x10000")

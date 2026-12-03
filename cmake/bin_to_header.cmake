file(READ "${INPUT}" HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BYTES "${HEX}")
file(WRITE "${OUTPUT}" "#pragma once\n#include <cstdint>\nalignas(4) inline constexpr std::uint8_t ${VAR_NAME}[] = { ${BYTES} };\n")

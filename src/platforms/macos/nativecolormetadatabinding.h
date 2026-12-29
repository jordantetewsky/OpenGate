// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolordocumenttypes.h"
#include "nativecolormetadata.h"

namespace Unbound {
// Resolve's third-party metadata functions are shared by sources and timelines.
inline std::optional<MacNativeColorMetadata::Functions> thirdPartyMetadata(
    const MacNativeColorDocumentTypes::Types &types) {
    using MacNativeColorDocumentTypes::Layout;
    if (types.layout == Layout::Baseline)
        return MacNativeColorMetadata::baseline(types.slide, MacNativeColorMetadata::Map::ThirdParty);
    if (types.layout == Layout::Beta21)
        return MacNativeColorMetadata::Functions{types.slide, 0x1001591a8ULL, 0x1001593c0ULL,
            0x100127144ULL, 0x11b976ec8ULL, 0x100127234ULL, 0x1001270fcULL,
            0x100e3ecb8ULL, 0x100126908ULL, 0x30};
    if (types.layout == Layout::Studio2121)
        return MacNativeColorMetadata::Functions{types.slide, 0x10015a314ULL, 0x10015a52cULL,
            0x100127b74ULL, 0x11d989720ULL, 0x100127c64ULL, 0x100127b2cULL,
            0x100e7f3c4ULL, 0x100127338ULL, 0x30};
    if (types.layout == Layout::Studio2122)
        return MacNativeColorMetadata::Functions{types.slide, 0x10015b854ULL, 0x10015ba6cULL,
            0x1001290b4ULL, 0x11d9bd7a0ULL, 0x1001291a4ULL, 0x10012906cULL,
            0x100e81a08ULL, 0x100128878ULL, 0x30};
    if (types.layout == Layout::Studio20)
        return MacNativeColorMetadata::Functions{types.slide, 0x100168c30ULL, 0x100168e40ULL,
            0x100131244ULL, 0x11d1a8c88ULL, 0x10013137cULL, 0x1001311fcULL,
            0x101291af0ULL, 0x1001309b8ULL, 0x30};
    if (types.layout == Layout::Studio2100)
        return MacNativeColorMetadata::Functions{types.slide, 0x1001591c0ULL, 0x1001593d8ULL,
            0x100127064ULL, 0x11baeca70ULL, 0x100127154ULL, 0x10012701cULL,
            0x100e4b89cULL, 0x100126828ULL, 0x30};
    if (types.layout == Layout::Studio2104)
        return MacNativeColorMetadata::Functions{types.slide, 0x100159c68, 0x100159edc,
            0x100127c9c, 0x11bb01160, 0x100127d8c, 0x100127c54, 0x100e4f3e0, 0x100127460, 0x30};
    if (types.layout == Layout::Studio2120)
        return MacNativeColorMetadata::Functions{types.slide, 0x100159bc0, 0x100159e34,
            0x1001279dc, 0x11d9892f0, 0x100127acc, 0x100127994, 0x100e7e568, 0x1001271a0, 0x30};
    return {};
}

} // namespace Unbound

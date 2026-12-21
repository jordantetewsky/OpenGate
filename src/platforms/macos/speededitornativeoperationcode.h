// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"

namespace Unbound::MacSpeedEditorNativeOperationCode {
// Admission for the recovered operation functions, independent of input leases.
// Full function ranges are retained under native-operation-adapter-20261123.
inline bool matches(std::uintptr_t slide) {
    const struct {std::uintptr_t address;int size;const char *hash;} ranges[]{
        {0x1046b00f8ULL,40,"195b5e2c1163d528c6209a0ea42b6e81097a1d7500f3207ac08582e7c50705fa"},
        {0x102f0b9c0ULL,256,"0fcd4d64f495b0270e8e8d8a9fa942eb4b41c5b1c3b007a38568689325fd2cb0"},
        {0x102d80948ULL,136,"fda3f8aae77de27a29f3039fa40dcf66002e91b3b9316a14b8b83985e3da0320"},
        {0x104285f0cULL,12,"267abfaa81ddff3544f282885721002987fb1f568d7e3fbde1b8af1608e47eb7"},
        {0x1046b7b50ULL,532,"7f11d32dba4db8cf4280872bfcd34125f04a09830f28a8e5d8b253d2fd29afde"},
        {0x10469e250ULL,972,"1d899111f49726fe4f1d7394619dd44857ce2b2bd709770c54962d9a46b96e4f"},
        {0x1046c2148ULL,500,"37b5a19ba2e8d1e9c6591c3c8b915cd61e335c12eae6d376a3f090cd393ffc20"},
        {0x1046c84e0ULL,512,"d4956874314e13aea6866f453437050808ba18d450f3e932c4547a4606fc5a21"},
        {0x103c0b3dcULL,2016,"cd46cd3100632c4d77d957b5d566edc5f4571a34d899ca6343843eeca3a89ef3"},
        {0x102efacb8ULL,24,"d13cdbd5ed1d0bb8ace2f47c41838803adabd3297e873c94379d217863e34bd4"},
        {0x102fa2640ULL,12,"2700f0ef5d131a4a899aba7458424630b6782997caab4cb8ba5481417655fa35"},
        {0x103b34ac8ULL,104,"31813d035ecfeb5f5d0953dfd3717f3de25888e9bc2a4a01122343e69e3a6b0b"},
        {0x103b3dbd8ULL,112,"1635bc9918d93ea304069baf03502e554ecd07bb626f8447238f690418682dd1"},
        {0x10469e800ULL,444,"a6762479367270568cc5bf0d3a58d1f9fb57faa43c9ef80859d4042cdc7cb4a6"},
        {0x10469e9bcULL,200,"cad13627f2be431e49b6ad5ccfba05486984d559815337d419afd2bf73f02b0a"},
        {0x1046acfc8ULL,5072,"0df7f827c04f5492a8811ecc5ab4fe22f19cf3f1ec3191dd6f1169d014a41f29"},
        {0x10469ed04ULL,7172,"728fadcfe1d63bebd582521aa59f289c74b4595839a2cf2e6004c8d86f9d0e84"},
        {0x10469c1ecULL,1812,"16bf0d0df123df781a4c18cf1bf2bdfb0f44460b9b33f44631902cb924478c53"},
        {0x102f003c0ULL,28,"9f2cb8854ed0589fe53521fab882020fa315c9e0e41961a9bc426bd6d09e7292"},
        {0x100058bc8ULL,16,"23302b30f83abf9b7c5eaa61ba6846e0f5078de46670f27fd24d89cdcff583db"},
        {0x1002adcb8ULL,204,"d864929b4a4cdd4f9cd5c1a821133f265cc626b74982f1152499f71c25c91d66"}
    };
    for(const auto &range:ranges) {
        QByteArray bytes(range.size,Qt::Uninitialized);
        if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),std::size_t(bytes.size())) ||
           QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
    }
    return true;
}
}

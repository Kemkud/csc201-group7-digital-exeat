/*
 * towns.c
 * The towns that a student can travel to, and the road that leads to each of them.
 *
 * Every town knows the town before it on the way from the school. So the road to
 * Ilorin is a chain: Osogbo, Ikirun, Okuku, Offa, Ilorin. Each part of a road is
 * written only once, even if it leads to forty towns.
 *
 * The letters are the road itself, in small steps. roads.c explains how to read them.
 * The roads come from OpenStreetMap, see openstreetmap.org/copyright.
 */
#include <string.h>
#include "towns.h"
#include "text.h"

static const Town towns[] = {
    /* name, state, latitude, longitude, the town before it, the road from there */
    { "Ede", "Osun", 7.7365, 4.4355, "Osogbo",
      "CdFADiEdEA0dKhGaHdaxbyitpBcmfpgpBhbjlhlnafijadIkeidenhAeza" },
    { "Ejigbo", "Osun", 7.9025, 4.3140, "Ede",
      "Cb0BJBN0HhCoBpFpCcCAAdJhanCiCeJgFrErKeRnQnRdQeYpYpTCRfQgRfDcQbRj" },
    { "Gbongan", "Osun", 7.4775, 4.3535, "Osogbo",
      "CdFABeBdckpnqnrvtgugpxqxvqruwjwiwjwjtjsktjtpykykyksjrjsjhagiqlrlmrviolgmgnfHhabA0G" },
    { "Ikire", "Osun", 7.3700, 4.1865, "Gbongan",
      "ahffjzc0bxfygyqtrufngnshtiqtgzqqrrcscsgvn0fBaE" },
    { "Ikirun", "Osun", 7.9130, 4.6675, "Osogbo",
      "eCKJOJQRRBOHNHQESOROYXEODNQQQYMDYAYAGIAFFK" },
    { "Ila Orangun", "Osun", 8.0170, 4.9040, "Ikirun",
      "XGaIHCFHCOBNdQBNAMFQNKdDAJhUAQIS0KFNbHHVPRNLIAHFEAMOYQGWFMGHbIGLaPbPENAVPPB0" },
    { "Ile-Ife", "Osun", 7.4825, 4.5600, "Osogbo",
      "CdFABeBdckpnqnrvtgugpxqxvqqtwjwjxjwjvkwlwBwCvBwBwCwBjFzXzWeIeeEFgPoJgPcQqTePmNaReLnOFJ" },
    { "Ilesa", "Osun", 7.6280, 4.7415, "",
      "bCECeHBNBM0OfDbKBCaHhO0EeOfNgKgYjXjXkXjXaGgOhOrQbLhIqBcElFkbdBhPhOdBcHhIodpe" },
    { "Iragbiji", "Osun", 7.9040, 4.6870, "Ikirun",
      "EAcRiOiFba" },
    { "Iwo", "Osun", 7.6355, 4.1815, "Ede",
      "Cb0BJBN0HiCpCpEnDcfrfrfrggvfufvfigereqerlwlwkxlwlwfsgtfsjuiuju0lGnFocuobpbjj" },
    { "Okuku", "Osun", 8.0180, 4.6725, "Ikirun",
      "FARkIbOFNFQ0OiOiSdRdQCNMMMJFJA" },
    { "Osogbo", "Osun", 7.7710, 4.5570, "",
      "bCECeHBNBM0PUoUuLa0BbA" },
    { "Ibadan", "Oyo", 7.4035, 3.9370, "Ikire",
      "AeFbN0qvquqvckErFrErGoFoBuAvetFrFrFrAnAoFmFnaubuHrHqHrAnAnSvan" },
    { "Iseyin", "Oyo", 7.9700, 3.5965, "Oyo",
      "fdfqFlApjiHcFCBbNzMzJhFjMmMyMz0sGfAoHrFbcocodeapasasCoAv0vFfa"
      "gGiAiDkKjAmKuapRoCqHoHpapEfAlCj"
      "OsNePkDe0mIhcB" },
    { "Ogbomoso", "Oyo", 8.1340, 4.2400, "Osogbo",
      "CdFADiEdEA0dKhGaTiEgRjSoRoBgcvIpEeBgOiGhQgK0MkReDrCrQsMA0fHj0giwjlHtJkKzZrZsVxKhLtRwRpQpPlOm"
      "UbKDLbOiOjHdP0HiUeHhMbHmOfF0ToSoLBGcDjbiIiIaDdJAHIdE" },
    { "Oyo", "Oyo", 7.8525, 3.9315, "Iwo",
      "bcLjAgSvFoEoJpbnVzIxOpOpWkVkPmOmWgEiFoFoHmLgRnCdCpUsUrUsUsNqNqDlQrFeDCIhOpcc" },
    { "Saki", "Oyo", 8.6675, 3.3935, "Iseyin",
      "cBFcDkTrIdDgJhT0UmE0IhWnXmWnWlWmVlWmWlSePFNiQrSeSeXoXpXoXpXoWqXpWqWqYiXjYkZkYjZkYkZGYFZGZGZF"
      "YGZFZGZGYFZGIaWfXeWfXfWfXeWfPEOKPGOGVmVmVmOANADed0" },
    { "Ilorin", "Kwara", 8.4970, 4.5425, "Offa",
      "TJTJRGSISIKKGNFMLQPOLYKXSOPhOhZfHmMqMqSdOfOgPoPpNwYoQqSmSnJnGnLrDsEsDsInJuJuBqBrHfDmQqOeQpVl"
      "PqNhNhTB0gGeKqAcbcAh" },
    { "Jebba", "Kwara", 9.1200, 4.8245, "Ilorin",
      "bHCCaCFB0DUBTASaRbYCXDYCWENhCeQmPEPDPLPRQSPRZQZPZQWIVHWIWLVKWLWKVLWKTPUPTPTPYXYXYXYXXSXSYSXS"
      "XSMFNBKGLCNJTHSHWDLaSCSBWgPbOHOGIIVHUGY0MfNdCFbA" },
    { "Offa", "Kwara", 8.1490, 4.7210, "Okuku",
      "OHNHHLSIKJQDQDIENBQEJcEBSfHEVFQKPJSFBdCC" },
    { "Omu-Aran", "Kwara", 8.1385, 5.1025, "Ila Orangun",
      "RUhQ0HdGcMAKIPaFgCbEEHaIFIeFJGAGLFfWAIpGcSdJUTDLNIEH0EkNLZCRAUbHCIgH0FWLI0JfIkSlSiJ0JeNbNCSS"
      "UFGFIBDC" },
    { "Ado-Ekiti", "Ekiti", 7.6235, 5.2205, "Ilesa",
      "EAcFPRTQSQJWJVJOJOIIEQEPFKOLEG0Q0QcOdNHTHSfMoMnFh0bENEMDDKPHPMOLIOHOEDGXcMEScVAPgI0IrOaLgCdE"
      "i0gHdJAEE0AIgAeQyWeUeTBKiEhSfDgQaNlMBJkNdNADbLDRLCPcEBFG0DdGFJaJcB0JeDnDeJjJtCieeEqFnIiLc0" },
    { "Ijero-Ekiti", "Ekiti", 7.8150, 5.0670, "Osogbo",
      "eCddaDFUcOIPHPBMbXDOGLJUIUMQGWiY0RaKlQjTAJKYaHeH0ICEOLJOJONOHYaIFLCTBTHX0SJGBEjG0EcDAGSUDOaD"
      "lHbDCSBRHUHFlFhKBEVcSnMaTGTFOJGJdGjDeLtSaFFJaPhVeIqMgXhEeIiGaLEODNaIfGpHhUnOAHlbiC" },
    { "Ikere-Ekiti", "Ekiti", 7.4975, 5.2300, "Akure",
      "acE0aDDBbFNLQBOIGIAPJDHLQ0PaEDCFHEOEVVT0SaRdRdEJHDNOScBjZzSeSeSeGeWcXcWcTEGaCCN0" },
    { "Akure", "Ondo", 7.2525, 5.1935, "Ilesa",
      "eAAS0RAHFMeOfOmGcgCIAUAU0TAUiVjViVfCvAvAjDdIeEwGwHwGwGwbwciArLsKrLrErEjFnVnUoVnUkYkXeRdQeRBH"
      "IHBHdTeTdTeTjUsUtUtGtGuFtGiFvWgJkYkYxVfIcIbObNeMnakKkDsf0bd0Aa" },
    { "Ikare", "Ondo", 7.5260, 5.7535, "Owo",
      "AbNcIeZD0YeOVNRERENGNGODOCHESTSTGKMGBOJKXQQOPOLELIJQLIHYPeO0EcRaZAJFQcR0RaIBSKSJRALCLaDOHBYQ"
      "WfMBED0a" },
    { "Ondo", "Ondo", 7.0930, 4.8355, "Ilesa",
      "eAAS0RAHFMeOfOmGcgCIAUAU0TAUjViVjVeCvAvAjDdIeEwGwHwGwGwbwciArKrLrKnEkndbtas0tavfsobgAiedpLqL"
      "yEyenEoDuevlwmqfqfn0o0ygsbtbyDpewkwlsExJsaveoCpCveoCoBbBmlknhaioggebei" },
    { "Ore", "Ondo", 6.7470, 4.8760, "Ondo",
      "ackGuafCkafIkBtjlctEhdnbockBrIpPpAmanalFhJhCseseuLogogmCtAjFpDpCpin0rFnAoArDpapamNmFnEsAt0nE"
      "nanbhC" },
    { "Owo", "Ondo", 7.1960, 5.5870, "Akure",
      "acE0dKaObNHNJICK0JCFbTbT0UIVPQEJaGB0bXaXbWbXmXmWcKAIFUGTFUFTAPAPfWfWgWfWiPjOtXgQrUhRhRhRjIjQ"
      "jQeTeE" },
    { "Abeokuta", "Ogun", 7.1555, 3.3450, "Ibadan",
      "0vpnltprkhtbqnlnlgsbgeoBsftgwbjdjhgmhnhinimfnfknlnjhviwjy0jetqofogqynlqhufvgkfopqljriirfsfvp"
      "zcylodpdnkmtmlfnfgrfqerfrmsnsgsgrjpnkpgpgziqkmqmaiHjF0REQfQgLlLtLtSpUAUAU0UAVhVhDgEzFzEzEzHq"
      "GqSuSuRvSuXmNcPoPbJALfKuFuFuCeOQH0NgFaHqHq" },
    { "Ijebu-Ode", "Ogun", 6.8195, 3.9175, "Ibadan",
      "0vpmkuqqkirahevwmhilsgzEneoeq0reiDeixgyhqGrGg0dFpQkAvGwFx0yax0uNtGtHuGtGsIucudnBoBtGuFtGyCzC"
      "mMnMwauCvCpIqIoKybycybsgsgsgsDsCilron0xh" },
    { "Ota", "Ogun", 6.6885, 3.2320, "Lagos Mainland",
      "B0dfahMeLl0lelKrKeJiFbUHUHE0PwNiAnNuNfIaIlOnJdKlFkphf0qjAc" },
    { "Sagamu", "Ogun", 6.9085, 3.6175, "Ibadan",
      "0vpnltprkhtbqnlnlgsbgeoBsftgxcjdiggmhnhinimfnfknlnjhviwjv0jcwsmenfiikrnlqhufvgkfopqljrkjqerf"
      "vpnbnbwkudmellkqmlgofgrfqerfrmsnyjyjvrpy" },
    { "Badagry", "Lagos", 6.4150, 2.8815, "Lagos Mainland",
      "B0dfahMeLl0lekEkBAmbaoddAgcd0fdepcjhlaceAsAsjodcodpektkiivpiyyjfzgy0ckAjobigLsLvLvAsAtDzDyDz"
      "isisisdzcydzmvctdtctjxjyqlqmeg0sAr0scpcpegmhcgicllgaCc" },
    { "Epe", "Lagos", 6.5840, 3.9835, "Ijebu-Ode",
      "0D0elfmpejpjDCeQcXcXcXuZgLnJxFhDxUxJxIneoejgjBvdxMq0wCscscsczFphtCod" },
    { "Ikorodu", "Lagos", 6.6150, 3.5065, "Sagamu",
      "eqerjsoooiojjlfqfrlslsevfwglpsflcocpemhlxxkokonjrfzazbzavgvhyAyAudviwiojmnlvmwkhmdmAjDwQwQaa"
      "DANKNJ0EiPLLDGAGgNAN0MBDIGNQfRAPAOBHJJcRgUda0Ed0bcaB" },
    { "Lagos Island", "Lagos", 6.4540, 3.3945, "Lagos Mainland",
      "fCccdlAAbBwJxIwJxIsilDfOkGsekBpeoEkEqSoElHn0gMDJCa0B" },
    { "Lagos Mainland", "Lagos", 6.5970, 3.3425, "Sagamu",
      "eqerjsoooiojjlfqfrlslsevfwglpsflcocpemhlxxkokomipftataubtauguhu0uAu0rgsgrgojjjoyozpipbfAbfhk"
      "igmoidcc0C" },
    { "Auchi", "Edo", 7.0675, 6.2635, "Owo",
      "DddB0EjTlOlOnDgSpGpNyCmPeLdFmDnCyExEyEmKfIoFfJyNzMxZyOyOyOyOyPyQyPdEfRCDE0GCGMHE"
      "LL0GgJEFQGFK"
      "DOCNBQBQFRERLPKOPKEKCMbEfDuadBoLpLpCpbpctEuDrKrJJMMDNAWEHDHNeT0OaNNYJIDYKUHZGYTKTLTKIUITDUCU"
      "LSHJPHPHLBHHaPaOBVCWBVdNdNkWlWkWASIHPGOGUOUNGKDAcA" },
    { "Benin City", "Edo", 6.3380, 5.6260, "Owo",
      "DddB0EjTlOlOnDgSpGpNyCmOeNfFyExFyEyEmKfIoFfJyNzMxZyOyOyOyOwPxOwPtFmJoEjGxBxAsasamDnAo0rEgbrh"
      "satboEoDfbrrphsHnPnPiCselopcjArGsFkAieyuodpdrarbsFsGsFibznzxokplfjfqfqfngnfvfvgwfvbsarbsunvo"
      "unwhviwhwitAqDrCwHxHsBsAnGnFpDn0kFfG0HdDlj" },
    { "Ekpoma", "Edo", 6.7430, 6.1405, "Owo",
      "DddB0EjTlOlOnDgSpGpNyCmPeMeEzGyExEyEmKfIoFfJyNzMxZyOyOyOyOtMsNtMtMfSCDE0GCGMHE"
      "LL0GgJEFQGFKDO"
      "CNBQBQFRERLPKOPKEKBQhFqbgBnKnKkChBpbpcuEvDsLsKpFpEeDrZkFnMtHtNtOtNhOhNeRmJiNqLrKpSpSjUjUiGfR"
      "gQ0RaRgLbT0O0NLa" },
    { "Agbor", "Delta", 6.2540, 6.1940, "Benin City",
      "LJdERUBLeIBJcRcScRfYgXfYgXfYBTmS0RaQmMbFdUcVdUdUGYeTdTeTePfOdRdSdRbYcXBWnQDSCRbYaXbYAWAVAWiU"
      "iViUfYeZfYfYaR0SaRfTeTfTAf" },
    { "Asaba", "Delta", 6.1985, 6.7320, "Agbor",
      "0O0NGTHTGSGTCTBUCTBTAVAWAVLWKWLWKVLWKWCRcWcWcWdVcWcWjUjUjUjUjUhYhZhYhZhYhZhYqZrZvShMiYiZiYiZ"
      "iYEQEQ" },
    { "Warri", "Delta", 5.5175, 5.7500, "Benin City",
      "jibDf0kFsBsGuBuBuCuBuBwAvAw0wAxExEwFxExExExEwFxExEsasbqBqAyNyLzLyLoCoCucuducpBqAmFmKnJgLeTgN"
      "hMhGkDk0vgwhtDuCrcscmDnCpdyFzEyFzEqFrFvLjCwcwcwcuGtHuGuGvKwJzDyDzCyDzDqhrifBibmheilgegdvEb" },
    { "Kabba", "Kogi", 7.8275, 6.0750, "Omu-Aran",
      "CbGGEKgCnAo0qUxVxUeGbJCUbSbRAUlVlUhYhXhYiPbIAQETJTBWRZGOGNPTPUPTPKGIGOGOBSBSBSEODOROROOONOYU"
      "YTNTNTMLLDIQHQWULPKOOMOLKYLPSLJPFQaPIWBRAQfKoKhWqPhXhWhXmUcScRAQAQOVCNGNGSFRJRJR0RqPqBrBpOqN"
      "vKwJvKwJvKtKtKtKtCv0v0vcnArbyJyJgFpYgUmQxYqKqJjNjMmMnLhCrBsAsDrDsDvPiPjOqVxPyOkKsGsGnKoJjCrK"
      "sBkhdD" },
    { "Lokoja", "Kogi", 7.7970, 6.7405, "Kabba",
      "DdMJBKIZ0P0PDUDTDUGOFNYWYWOSORJYIYLVKUEZEZEZ0Y0XGYFZGYCSDTCSdPjMgRaVdYjSeFtMtNtMeEkWkWaRaQaR"
      "hUgThUnWnWqTjGnCcWdW0TaTkRjSkRgQ0S0T0SHPoZjJeQDSDRDAaD" },
    { "Okene", "Kogi", 7.5510, 6.2360, "Owo",
      "AbNcIeZD0YeOVNRERENGNGODOCHESTSTGKMGBOJKXQQOPOLELIJQLIHYPeO0EcPaOaNBHEDRVHDDIW0NRPMSBVEOEObP"
      "0IDIeChdeNGQaRCRCRMVaPaOATcOdGfDbLAQfZbWcWERDQDFLJDLcNcMaZbYdJ0GkXkXgGiR0HMWMWHSISHSHIBINXEB"
      "Q0P0ADgREKQFNcMcGBGKPQOPEHPGCRCQCRJEmK" },
    { "Abuja", "FCT", 9.0580, 7.4945, "Gwagwalada",
      "B0aLDNcGFCJTJTVSUSYMXMGDADnYoYnXoYkXjXkXkXjZjYgWgWbMBMLWSWSWLXLYLXJQJPNOZXYXJPJOKDFSFSJQJQcC"
      "EH0C" },
    { "Gwagwalada", "FCT", 8.9435, 7.0820, "Lokoja",
      "AdCA0JWE0FZaPCJbIgRVHDNCP0PaZlUbRdRdSERFSE"
      "XCWBVIUHVIHcStJcHAVEUESSSRSSOGQbZrUcUcTcUcKANFMFVD"
      "TKNDMDRPQPZPHBVcJCXNWNXNWNIJHZJJSISIQAPAJDGGQXQWPXQWFEJDSCTCSCIbPhPiKbWHWGK0ZgYgZhYgZgYgZhYg"
      "ZgWDVDWEVDWDUFUETFUEYLYLYLYLLHXWWWXWWWOXNWOXHHXFWGXFZKYLZKVQUPXEXEJH0CbbCfdmAmb0" },
    { "Bida", "Niger", 9.0805, 6.0100, "Mokwa",
      "cFHUGUHUFJEPEPEXFWEXEODOHPDUHMHUHT0LjUjUpSqRpSrLsKnPhPhPBXBWgRfRgRzLzUyUzUzUtUuUAOHSHSIKFUAQ"
      "0QsJsKsJkTlSkTePvQwQAENSOTNSIPGBIaZOJCXfPACCBQAPQGXZFXAQbXcXbXcXkTlTfTlRlRyXzXyXfYfXiSiRETgZ"
      "0OcUALhMdUfRgQaRbSaRsTsTjTjUkTjTbVbE0Kj0" },
    { "Kontagora", "Niger", 10.4035, 5.4730, "Mokwa",
      "cFHUGUHUFIEPEPFYFZFYVTVSKOJOVVKIZJLJUDUCMLYLQbQcEKIKLZZYIFLRGEXIWHJbFBNJNUOLNLGLRNRMRNSTOFVM"
      "VMVCUCUIVPUOVPFSVbVcVbVcOcNdUBUBSbUCUBRcRcTITJTIRKRJOAO0IgLaRmQnOiUcVdUcSgMASbScNDZKPBPANGOC"
      "XJWJVEVDNcNdZjYjOcNdUcWEVDYCZCYCUgUfUgSATeUdTeUBUCUBUBVETNZWZWPLVMVMMFI0CW0O0OABBbAA" },
    { "Minna", "Niger", 9.6150, 6.5470, "Bida",
      "VAJaAIfPPPOPNRNRTOTORSQKPJNKMKUVUUSMTLSMPOOOQVZVLRLRSQRPMULTMUIRHQURTQPIPHFFGNGNBOMYMYbSIRJR"
      "IRGESGRHSGLFPUQUPTPUQJQIOKNJXKYJXKXJRTQTWUVTHSGRMeBMOTC0" },
    { "Mokwa", "Niger", 9.2950, 5.0540, "Jebba",
      "BacfJcVlJcTFJNINRIZVCHGEKPJPRDBHMJMaFLPNIMEOGKaEFJBWBXBWcGAIbMGZEELEEENYAFHQGPMTLTMTCFaC" },
    { "Suleja", "Niger", 9.1805, 7.1795, "Gwagwalada",
      "B0aLDNcGFCGPGPGIVSURWMWLWMTWTVTWVMULVMULPBOAPHOHmgfqTcNkQfQfVnVnVnJb" },
    { "Akwanga", "Nasarawa", 8.9110, 8.4090, "Keffi",
      "CbPEAHeQkQAOdPjNjWdPdOAGGJFZbOcNGXFXGOGNANbWbVbWeWaZaZaYaZCKXSEJAUAUAUAUCOBNFQlVaTGUHVGUJHGa"
      "SgZBOQHRfUEQeRBXHVHUBPaRaSaRiOiN0Q0Q" },
    { "Keffi", "Nasarawa", 8.8465, 7.8735, "Abuja",
      "0dCbEGsLDGAGjW0WqXqBgEdGaLkQAGKVFXfPgOkKeUeTBNoX0NaNcIhIyanEpapaqGiaqBmFpLpFhFcG0RcGlPnHrPeM"
      "hIdZeZhSiRpNaUbTfMaObNgSbZBRARpecB" },
    { "Lafia", "Nasarawa", 8.4940, 8.5155, "Akwanga",
      "0eoHoGqFqFnTgPpNnFoFrCjCcF0N0MCELFCKkPqMdRiGAIeJmDmanazKsBdK0LeEwek0pHnaobrFscsdgChQmHk0pGv0"
      "v0v0v0v0v0rDsCuhoAehurtmummeihmdobpbnfiaab" },
    { "Jos", "Plateau", 9.9285, 8.8920, "Akwanga",
      "0dGaLFFAOiNcRDLbZmScScSgSgVJPJTATAQTSEHbODKdZdZeNeRARARAQDQHQHJVKITGSFN0NaKCLQKPTKUHTMSVPMOL"
      "CGCPBOLNGNFMXVXISNXHWGXZZIEDMjWdWeNeOATeICUAMgNaMaQpAyLjHAPGPFAXAWAXFYFYFYOLUcMgDBEOaIELNPNO"
      "JRJRJRSVRVSVSURVSVIRIQNINIPDPCFDFQFPEXDXPIOIGJUTFVFICHObMlJcV0TEWBS0IdZBZMTbRDObUCPcSHSGUDHG"
      "BJEJQFGEVhVC" },
    { "Makurdi", "Benue", 7.7335, 8.5215, "Okene",
      "fFgBlIiNaEnCiKgLAFMODZfVfVfViObGCPCOCUBUCTBU0Q0QBEJJGQaTbSaTfMwXwWgNbRcSbRaUaTaUdSeTdSfImGfF"
      "hTiShTaVDRDSDRbHeHrKqLrKeFeVdUeVeUmQmQhYgYhYAZAYDJQSEPAZBZAZeUeVeUFTFTeZeYCOHSHRAT0TATcKpUpT"
      "dJ0FLZQQAHfVBSJXIYJXIOHOPQOVRFWOSGRFgVgVgVhUgVgVhSiRjTjTuVuVjUjTjU0RAR0RCIRZDQIQEYDYbXbWIVIV"
      "CSBREOENCXBWgYiQiQfRfQiTeSeSeSjQjPjXeCfbeOeN0RDRDQ0PaPDPCPBRBRBR0NaNKHCFfVCEcNENeFgVcSjDkekb"
      "oDkcpEpEj0nDCJ0IiSiZbUCKMVDODOCUCUdPkOBJaNcUdUAPAPfReSfRqWbNEMORHOHNFa0JKFADMKLTNLMKRUBQFOKR"
      "MOLOPXOWFULXENJSGFWpTbUbTbTbQCPBXMZDYCIHNFMERbITbYCNCMAQOYDZCYIRIQORNRORCOBOJNINJSIRKOKNLTSX"
      "RXBPBPHPHPDVCUDVDEYTfPQLELF0Hj" },
    { "Kaduna", "Kaduna", 10.5265, 7.4390, "Suleja",
      "GbCMHHCHCTDDHAaEUfPAP0NEMEYNU0UAU0LCUSUSURUSVUVUVUUTVUVURMRMSETFSEJFRTRTRTNMNLOPNPSJTKSJUDTD"
      "UDTDVMVMPVTKTKJ0UdUdUeUdWBXBWAWBUbTgOBOAYfXfKBQJQIZGZGL0XgXgYfXgXgZmZlZmThShThTcUbTcTcZqYqXi"
      "YiXiOiNiVfVfVeVfVfT0S0T0VeVeWfVeVeXEXFXEXERGRFVOWPVOVOVDVEVDYBXAYBXAYBPDODJbABBSBRO0N0MhPCKe"
      "Q0Q0JMRJWaBSGa" },
    { "Zaria", "Kaduna", 11.1115, 7.7225, "Kaduna",
      "SdGBCdD0LPDBRbQcPCUHUGUXLHRBSARBXKXOWNNRMQOIMBXaYaXaKCQLQAQATRTQLUQHLONKNJJMPGOFPIOIEICYNXCV"
      "HJWKWJPCQaQaRiQDPCSaRbSaQMQLULYUTESERCSCRCQGDPDObOYOTDTD0B" },
    { "Kano", "Kano", 12.0000, 8.5170, "Zaria",
      "DeF0JgNvCBBcECEGFSGSFSGFWJJQJPRNWIWHVIWHTVFPEPQTPSQTVPWWXWWWRLSMRLNRMSNRHNHNEM0PcWbXcWcWbXcW"
      "FXGWFXMORMGOFOUTIUIVIUIUNSNSKVYQTVSUSMRMNHNGSRSRSRLWKVAP0OJXSUSUITISXYXYWYXYJNIMHEXFXFWEXFNb"
      "MbQBQBV0WAV0UcUcFADDMVLVMWMVLVMVNNNMTVSVTVIETCUBTCTBWIWHZWHDI0IcUsVtUsJab0CjevPfCDDa" },
    { "Funtua", "Katsina", 11.5235, 7.3090, "Zaria",
      "DeHaIfIoIpHfFnCpHjHnGnFfIsHsLtKuCzKqKrOyOzNyOzOyIvKrJsJyKsKtMqAqEpMxMxSkTjSkXfQlPmJqJqHrHsVs"
      "TeSeTeYcZbYcSdReVcVdVcUcVdVcOeaeCa" },
    { "Katsina", "Katsina", 12.9910, 7.6020, "Funtua",
      "GCBMGHeJEXEWEXEL0MJSJRDSDTDSGJONOGNFNHEGVLSGRRRIRJRIKDEEIWPOZIYIZINHQNPNYZPMOLMWFQEQKPDSZYJN"
      "IMUQUHXEXEXFXEXEXETHZBVJWIVJOJOIVHWGVHVGVFVFVFSHSISHYIYIYINHMHWLWKVLWKWLQRRSQRQOXZWZXZYEYDQa"
      "NCMBXFXEWHTVQWPWMnEcY0X0YaX0Y0YiYjYiYiXjYiYiYjYiZwYwZwYwGdIoPkOxOxOxRsQsGbQ0P0YjXjNbVhVgVhVe"
      "VeVfVeOaOaOdVjUkRlRkRlYhYhXdWdOgNgUcPjWeVeSoRpRvQvLcaF" },
    { "Dutse", "Jigawa", 11.7565, 9.3400, "Kano",
      "eBeclDDVcIhArPrPBMNKBFjOjOfQfQmOrOrZsYrMoSoJiLyUiQjPwYsPrPsPiYfVfVfUfVcXdWiVhDmPmPLTFUETFUET"
      "JTSRRQHVHVIUHVHVQWFPEPmVmVeWfWeWfWlQiUhTiUiTAGGWHWGWGWGWHWGWjVjViVjUjVjVCZCYBZCYvLwKuGuGABcB"
      "xEebmksDfaBAaEBFGCJb" },
    { "Gusau", "Zamfara", 12.1705, 6.6640, "Funtua",
      "FCKgRpQqLrPnPoHnEqEqLsJgOqZmZnZmYmZmZnZmPpOqXrXrTwFkUtWoMpMpKuKuKuKuNeMfLlKpJqLwLoHpGqJkQiWr"
      "VrZjZpNfSiRjQbRrVmWnVmZfZfZfOgOhRlYiZhYiSkQmQnEiKjOrNsdmenAq0qEqErLxKybpcqDyDyFqFrKpIeNrgg" },
    { "Sokoto", "Sokoto", 13.0625, 5.2430, "Kontagora",
      "bCbe0o0pbncoenfodoepBvAwEzdwdxAoEjKoOnNnFmErDsOtOtOtOtHxGwHxIrIsIrIxNqGmGnAjeresBrDkLrLrKyCj"
      "ArArArJtJsJtEpEpEgRlQlKrLqKrRqKpJpTuXoNmNmUoXxXxSwSwHfGpIiFxExQuPuLjPfPgNiXcMkTiNmPbPcOgQlPl"
      "MdRBRATeVGUAYKT0KBOHNHQGQGTCTBZdYdZ0YAZ0ScScPgPgWoWoOyQuZpRzQqQqOlOlSrSrWlVlWlVcWbVcQeQeVcVc"
      "OjOkHpUoTjPbOcSiShSiVgUhVgLiMsMnMoQwLgJoPeOeVdUdTeTfSeTfYjYkP0PaTcSdXBXBXAXBWIXIWITeTeQhSBSA"
      "KaVlUlTiUjTiUuUvOgNgRbRbQhQiTgTgUkVjUkUkVcVdXBXBSbRcSbReReXeWfXeWeXfWeM0UDVCUDUCXGWGNAYcShTi"
      "ShRcScRcQBWNNBGNSMXUSWERDQLRKRUUHQHPLPLOKRLSKRHQGPMSLSLYKXPYQYPYRVSURVJXJYIXJXPUOUFMDMCYCXCY"
      "KWKWKVKWEWDWJQJQFUETFKTXSXLSKSLSRURNRORNUKUKTOSNXEYFXEFDNQPDODQROKPQENDNVTSHRGRLQKVHUGRPJFEL"
      "LRLQGOVHJKOFNFHFYINJMIKOPJPIXJXITETEXQZGNBHbWDVIVHUIVHVIZQSBRAGO0BeC" },
    { "Birnin Kebbi", "Kebbi", 12.4535, 4.1975, "Kontagora",
      "bCbe0o0pbncoenfodoepBvAwEzdwdxAoEjKoOnNnFmErDsOtOtOtOtHxGwHxIrIsIrIxNqGmGnAjeresBrDkLrLrKyCj"
      "ArArArJtJsJtEpEpEgRlQlKrLqKrRqKpJpTuXoNmNmUoXxXxSwSwHfGpIiFxExQuPuLjPfPgNiXcMkTiNmPbPcOgQlPl"
      "MdRBRATeVGUAYKT0KBOHNHQGQGTCTBRcQbRcRAQAWbSAScSdOfOgWoWoOyQuZpRzQqQqOlOlOoOoKhVkUlVkVcWbVcQe"
      "QeWcVdOjNjHpUoTjPbOcSiShSiWhWhWhIhLrMnMoQwLgInPePfVdUdTeTfSeTfYjXkQ0PaWdVdUBUBTAUBQDZKZKIBTe"
      "SeQhXBWAKdQjQkTiUjTiUuUvOgNgRbRbQhQiTgTgUkVjUkUkVcVdXBXBSbRcSbReReXeXeXeNdMdSdSdQaUDUCTDUCYG"
      "XGNAYcShTiShRcScRcQBWNNBEgTqTrRwRwSwRxRwRwKyRoDxCxGqFrJsIsJcY0XaY0VcWcVbWcVcRGRG0f" },
    { "Bauchi", "Bauchi", 10.3105, 9.8440, "Jos",
      "NBDCVfRBDgGaIIPFPFURQBKRQRFNENETDSMWLVJWJVCWDQDPGSDVHU0JdVeVBRFXFWFXIUIUITIU0NINCWGKGTHSGTMT"
      "LTMQKSJTKSWMMNMNOKNKNHMHMPDXDXHVNUDPHRBRDNCMaIgOaSaTaSBVDPDPAKcUcUdNdMaQgO0HIPCXCXFOEOJOIOAR"
      "0RESDRQZSYMXLPKOHTGSQPPOIWIVAJcSDXARITCWfY0OgHgd" },
    { "Gombe", "Gombe", 10.2900, 11.1670, "Bauchi",
      "b0AEI0DOfSfRBUfDkQlQiTiTeFjYiYjZiYjYaOFOENDQDPfS0NcMgSgSgSbUbUbUbUAN0MiImHfTAHKQCVBUcMJVIVIZ"
      "0KeJCZCYDIBSARBSfNJODUCTHYHXGYHXHYAWBWAVAWLZgSAOFZGZFYGZFZBRBQBREVEVDWEVEVBTBSPYPXOYPXPYCSCS"
      "BRAQhWiXhWiXhWiXhWCSCRdRdRiWjVeQeQgNgNjLhOiNcOcOiSjRiSaZaZAVAUBVAUAV0X0XAX0X0XcVcUeXeXILbOFA" },
    { "Damaturu", "Yobe", 11.7470, 11.9610, "Potiskum",
      "bbcRcQcRocFV0JgUfVgUdZcYdZhNhUgThUcSdRbYcYFWFVDUCUDTCU0XdZdZdZeZdZdZaZaZaZaZaZaZFXGWFXATATAT"
      "HZHZHZaXbWaXDWEWDWEWEVEWFWEWEVEWDYDYDYDYCYDYDYDYDXDYDYDYCYDYDYDYGPJ0bd" },
    { "Potiskum", "Yobe", 11.7125, 11.0775, "Bauchi",
      "b0BER0R0ScPgFW0VaVCXFKVZVYFVFVEKOPVMVLKYOOPYOXZPYOLPKPZTXYWXROFM0N0MEODNTTTTTSTTYJYISISHTGSF"
      "XUWTZNZMYNZMRZRYJHYMXMPZQURTQUWRWSWRWRZHYHXOXNXOYGZFYGWJVIWJVCVCR0Q0PEPEWLVKYDYEZDYEYDZSZTZS"
      "ZTZSZTZSQVRVQWQVRVQVYQXQYWXVOUPUOUORPSORNWNXNWJZKZJZJZQVRVQUQVGQFPBWBVBWHXIYHXHXIYHXRWRWMMMO"
      "LONHNGQCQCWNWNWNUIUITIUIVJUJVKUJVJTCSDTCHHITHTNbaEKE" },
    { "Maiduguri", "Borno", 11.8470, 13.1570, "Damaturu",
      "BDjaBHaTaUaThRhQ0W0V0W0V0WgZfZgYgZaJEOGOGNDXDWDXMWLVMWESFSESBOBOAO0NGUFUAYBYAYBXAYBYAYFSGRFS"
      "EXEYDXEXLUFPEOEVDV0S0R0SFTESEWDXEWBQDOCNARARdXeXaNaMAXAXESESCYFQDYCYFYFXAZ0ZAZGVCQCPbSbSbSAS"
      "ARbUcUbUcUDVCUBPAOaZaYbZaYbTcTbScTeOfNdWaUbTaUCQCPIKDAIU" },
    { "Yola", "Adamawa", 9.2080, 12.4815, "Jalingo",
      "CaaCOaMjLpSiPeHeNVMULNLMKSJSIFOCNBJFCGCNCMEFFCWARcRdHBVQWPVQVPNYMYNYMYNXMYNYMYNYQVQWRVQWQVPW"
      "OVLMWQWQUZUYXSXSXSXSFTFTiVaHFUGVFUATKVKVKVGVFVLTLTKXJXKWJXGGZKZLZKGEHTHUHTOUOVOUIVHVcDcXdXcX"
      "dXcXdXcFzYzYzZzYyYzYzZzYzYdAsbtHuGgAfG0QfQnJiZDVCUIQCYRJBGhZhZhZgZhZhZhZCMSEcNjLiPjPfEu0uau0"
      "oGoM0DiICSb0" },
    { "Jalingo", "Taraba", 8.8935, 11.3595, "Makurdi",
      "MAbJnNmDDTfXfWAWfPfOARhOAOEXeZgNHZMVMWMVMVMXCMJPAGfSgRgFCIgObOlOlNaRdNdNrQkTAPcVBRMPCXBXbXaY"
      "bXbXJSIRdFKGLWKWCWCWCWCWIPHOaVaVMRMQBNBNEUDTEUIQDPDPFIaKOUPVOUOUEVEUXTCOaNaNFSFSdYdXGTGUFTGT"
      "BWcPAOAOHRCNBMTXTXHRHRGTFTJTCLbTbSgOhOaUbTaUHXGWNWOMHTeLbNhTdWdVAQ0PfOgOfXfXkZcTcUdTcTeQCCER"
      "FRERPYPYPYOXPYPYOZPYOZPZOZPYOZOPTOSNTOVNWNVOWNVNHKMZLYOTOUOTOTEWEIPROQPRRJRKRJHGKWKXJWKXKWDW"
      "CXDWCXDWCWDXCWIWHXIWHWGLMKWOWOXOWOWOWORYRYRYRYRYRXRYRYRYRYTUUVTUTUWQVQWQWQVQWQHLLYLXMYLXLYZT"
      "ZTZTZTWWVXWWVWWXVWKQHUGVHUTUSUTUSUNXMWNXMWIIZRZQEECICUDVCUDVCUGYHZGYGYIWIWIWIWKWLXKWFXFXfQfP"
      "0FLTPRPRIOIYIXIYHXIYIXFKGFcLdFoJpJlR0HKZIa" },
    { "Enugu", "Enugu", 6.4415, 7.4990, "Awka",
      "dbTN0LdJKQJQCAKSKSKSNOGSFRBHeNIMAF0XaY0X0XaY0XBFMMFVFUJUUQURUQVOVNUOVNVOONONWNWNPNPNIYMPSKNC"
      "MBQGUR0HiPiODL0FxWp0cDhehAAKfFBDLIbE" },
    { "Nsukka", "Enugu", 6.8575, 7.3950, "Okene",
      "fFgBlIiNaEnCiKgLAFMODZfVfVfViObGCPCOCUBUCTBU0Q0QBEJJGQaTbSaTfMwXwWgNbRcSbRaUaTaUdSeTdSfImGfF"
      "hTiShTaVDRDSDRbHeHrKqLrKeFeVdUeVeUmQmQgVgUgVcQtIrBpfwDqlyhoBoFtdueoApArEmJnIlcuAgFfJmJsEkImF"
      "oCvIo0o0nCfDohxrqeoApAuexJaNgWhXgWBWAWdPCQBPhShSgGhOdUfJASASbJtZuUuUcRcRlWlWaFDUDThViUcWcVuW"
      "uVjUjUqQrQiOjNeSfSoUbHALgZhYhHrOfHqImMjOkOaVbVaVbVdKBLbGjMlVxTqCqBgeaSGF" },
    { "Awka", "Anambra", 6.2125, 7.0720, "Onitsha",
      "EADSnZcLITIUHTITTQQHQWQVQWNFMFUMUMJSISdJuWuVuWoXoXbScRCPCOEHSQDIBShTdb" },
    { "Onitsha", "Anambra", 6.1500, 6.7855, "Asaba",
      "DEcFmHxKmBCdhEs0tas0kDABgRfRgR0KJTPrDBO0" },
    { "Abakaliki", "Ebonyi", 6.3250, 8.1135, "Enugu",
      "CCCfPMHJJBFT0HfMaOcDCHeRfRaJHQGPFTGTFTAIfXeXfWeXfXASATASbOFUJUJUFRER0OeMlOmOqNrMyPwUfHbXcYbX"
      "cXgZgYbQcQiWiWEXEWaGhPdWhTgUhThTuVuUtVuUuV0NaMGOhIAI" },
    { "Owerri", "Imo", 5.4835, 7.0335, "Onitsha",
      "o0dbuTnbocqEhGjPjOtIjAxeogogkBjbtJtIlNoLpKf0iek0menenBoBtPsPtPtHhOyOg0rjsdogihrasaoboctDsEtD"
      "tDp0vIvJuIvJvIjMwQwPwJwKwJwJcCiTyRqGmAnApGqGrgrErDsKmcqIjKgDyKyKkIdJpRxSDQoG0C" },
    { "Aba", "Abia", 5.1065, 7.3665, "Owerri",
      "0ckBuLrRrQnWcOdOnUmUnUnUiWrRrRoWpWoWpWmUlUmUmUmNnNdHbToYbMfFtLmMcMBPBPvaw0vaxAx0xAnbobuBvBuA"
      "vBuBkKfOfNxWxVd0nl" },
    { "Umuahia", "Abia", 5.5250, 7.4940, "Owerri",
      "lXaJDNDMnU0P0OfLaLAKKYeXCOCNAWbKIR0JdNeMmKaFGYJMJZLKXCUQEEBJRUHYNMMMFSHIFQDOCN0REPEPEIONDR0H"
      "jOAOANoMAGcEjGeGbTBMgKdPqTcFcNAJeMDHfMqaaGDA" },
    { "Uyo", "Akwa Ibom", 5.0530, 7.9335, "Aba",
      "aaOME0AKgXdWdWCWCVBWCVHVIWHVHVIWHVEXFXEYEXFXEXeTeSDXEWDXbRCFJHQZPRGO0SbFdBaCqNmXmWrZvSuSvSfU"
      "fTeVeVeVeJgGrKsKrPrOrPgUhUgUhURbEEMEeGCE" },
    { "Calabar", "Cross River", 4.9590, 8.3270, "Aba",
      "aaOME0AKgXdWdWCWCVBWCVHVIWHVHVIWHVEXFXEYEXFXEXeTeSDXEWDXbRCFJHINHMKIMYcWvSkTkSGJBIaUCNCN0QaP"
      "JYKXJYAVIN0TgL0KDMKQBKeSfNfNAUbHrQgQiMvRwQbGCFLLHPRERQGSaPgTBNBNGQFP0HeVeVeV0NiI0RLPALaJlWAT"
      "AScTEPLPUQFI0LkQfUfTBGKWJWKWBRgPtShXuWfNkNgOpDhapnyajBkFmezEzEmDnCiEtEuEdbimavmlsAs0sAxcxdjf"
      "gakheG" },
    { "Port Harcourt", "Rivers", 4.7775, 7.0135, "Warri",
      "eBEWDFLGEIIGLCGbQIQHNbMbAPAOgSCBHMFTEZEZaNjWaOaNdDsIsIcOcNsRsQhThShTdWdVqUpYpYyEyDyEyDyEqYqX"
      "wLwawbvGvGkaxCvgn0naqLqLnCoBoPpJkOlOuOvOuOvOdSdRETETGKMLCG0GfTjJtEuEkFnToTnToTuUuUuTuUbKFY0T"
      "0T0T0TbHnVnVrTnWoVnWoVePfOlHaLFMCWDPDOAWcVcWdVcVaT0TaSaTFUEVFUCXCXbLjPjPcIAKFOEOcUbUcUlLrHqG"
      "rHsGtGsGlAqdqdmEoVoVuSvSgXgWeJtVtVtVtV0KJYKXJYkSlScNdNgPhOnDcMpJnOgbmCnCdbhAzCjEfDbEABeEuLnP"
      "0BkEABkHbCBB" },
    { "Yenagoa", "Bayelsa", 4.9270, 6.2675, "Warri",
      "eBEWDFLGEIIGLCGbQIQHNbMbAPAOgSCBHMFTCRDQCRbNiUaOaOuKuKcOcNqPrOeGgShSgSdWeWpSpYpYyEyDyEyDyEqY"
      "qXvKwaxavGvGkaxCvgzarLrLnBnBpQpJkOlOuOuNuOuNcFcPdPEUETGKMLCG0GfTjJtEuEkFnToTnToTuUuUuTuUbKFX"
      "0VaV0UaVnWnWqRmUnTmUrlrlumulvmumvkumvnumvnmPiAayhrmscpuwelEwOnBgmtecaDfc" }
};

/* Returns how many towns there are. */
int countTowns(void)
{
    return (int)(sizeof towns / sizeof towns[0]);
}

/* Returns one town of the table. */
const Town *townAt(int i)
{
    return &towns[i];
}

/* Finds a town by its name, in small or capital letters. Returns NULL if it is not there. */
const Town *findTown(const char *name)
{
    char wanted[24];
    char found[24];
    int  i;

    copyText(wanted, sizeof wanted, name);
    toUpperText(wanted);
    for (i = 0; i < countTowns(); i++)
    {
        copyText(found, sizeof found, towns[i].name);
        toUpperText(found);
        if (strcmp(found, wanted) == 0)
        {
            return &towns[i];
        }
    }
    return NULL;
}

#include "crypto_types.h"

namespace serialization
{

  // Explicit instantiations for crypto type serialization
  // The serialize functions are defined inline in the header.
  // This file ensures they get compiled into the library.

  void force_link_crypto_serialization()
  {
    crypto::Hash h{};
    crypto::PublicKey pk{};
    crypto::SecretKey sk{};
    crypto::KeyImage ki{};
    crypto::Signature sig{};
    // These would be serialized via the inline functions in crypto_types.h
    (void)h;
    (void)pk;
    (void)sk;
    (void)ki;
    (void)sig;
  }

} // namespace serialization
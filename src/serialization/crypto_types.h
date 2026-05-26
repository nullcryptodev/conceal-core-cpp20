#pragma once

#include "binary_stream.h"
#include <crypto/types.h>

namespace serialization
{

  // Serialize crypto types as raw 32-byte blobs
  inline void serialize(crypto::Hash &h, ISerializer &s)
  {
    serialize_pod(h, s);
  }

  inline void serialize(crypto::PublicKey &pk, ISerializer &s)
  {
    serialize_pod(pk, s);
  }

  inline void serialize(crypto::SecretKey &sk, ISerializer &s)
  {
    serialize_pod(sk, s);
  }

  inline void serialize(crypto::KeyImage &ki, ISerializer &s)
  {
    serialize_pod(ki, s);
  }

  inline void serialize(crypto::Signature &sig, ISerializer &s)
  {
    serialize_pod(sig, s);
  }

} // namespace serialization
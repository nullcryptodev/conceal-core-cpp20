#pragma once

#include "transaction_types.h"
#include "binary_stream.h"

namespace cn
{

  // Forward declarations of all serialize functions
  void serialize(BaseInput &obj, serialization::ISerializer &s);
  void serialize(KeyInput &obj, serialization::ISerializer &s);
  void serialize(MultisignatureInput &obj, serialization::ISerializer &s);
  void serialize(TransactionInput &obj, serialization::ISerializer &s);

  void serialize(KeyOutput &obj, serialization::ISerializer &s);
  void serialize(MultisignatureOutput &obj, serialization::ISerializer &s);
  void serialize(StandardPaymentOutput &obj, serialization::ISerializer &s);
  void serialize(MultisigPaymentOutput &obj, serialization::ISerializer &s);
  void serialize(DomainRegistrationOutput &obj, serialization::ISerializer &s);
  void serialize(DomainDeletionOutput &obj, serialization::ISerializer &s);
  void serialize(TransactionOutputTarget &obj, serialization::ISerializer &s);

  void serialize(TransactionOutput &obj, serialization::ISerializer &s);
  void serialize(TransactionPrefix &obj, serialization::ISerializer &s);
  void serialize(Transaction &obj, serialization::ISerializer &s);

  void serialize(BlockHeader &obj, serialization::ISerializer &s);
  void serialize(Block &obj, serialization::ISerializer &s);

  void serialize(AccountPublicAddress &obj, serialization::ISerializer &s);
  void serialize(AccountKeys &obj, serialization::ISerializer &s);
  void serialize(KeyPair &obj, serialization::ISerializer &s);

} // namespace cn
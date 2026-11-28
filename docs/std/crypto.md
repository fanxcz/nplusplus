# `std.crypto`

The current `stdlib/crypto.npp` module exposes `hash_sha256(text: string) -> string` and returns the digest as a 64-character lowercase hexadecimal string. The implementation is written in pure N++ (`crypto_sha256`) using integer and string builtins, so it works on the LLVM path and on the builtin x86-64 native backend. Direct `sha256(...)` builtin calls are lowered to `crypto_sha256` when the native backend is selected.

## Example

```npp
import std.crypto

fn main() {
    let digest = hash_sha256("N++")
    print(digest)
}
```

The current wrapper hashes the UTF-8/string bytes. It does not expose streaming hashing, HMAC, encryption, signature verification, cryptographically secure random numbers or password hashing.

**Security note:** SHA-256 is a general-purpose digest, not a password-storage algorithm. Do not store passwords as a plain SHA-256 digest; use a dedicated password-hashing algorithm such as Argon2id or scrypt in a suitable maintained library.

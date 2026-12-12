#!/bin/sh

# This (re)generates the OpenPGP v6 (RFC 9580) certificates and signatures.
# It requires sq 1.3 or later, built with post-quantum support.

set -e

export SEQUOIA_HOME=`mktemp -d`

for suite in cv25519 mldsa65-ed25519; do
    sq key generate --own-key --without-password --name "librepo v6 $suite test key" \
        --profile rfc9580 --cipher-suite $suite --can-sign --cannot-encrypt \
        --expiration never --output "$SEQUOIA_HOME/$suite.key" \
        --rev-cert "$SEQUOIA_HOME/$suite.rev"
    sq key delete --cert-file "$SEQUOIA_HOME/$suite.key" --output "$suite.pub.asc"
    sq sign --signer-file "$SEQUOIA_HOME/$suite.key" \
        --signature-file "test_data.txt.$suite.asc" test_data.txt
done

rm -rf "$SEQUOIA_HOME"

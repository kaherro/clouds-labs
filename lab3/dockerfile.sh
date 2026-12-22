#!/usr/bin/env bash
set -euo pipefail
case ${1:-slim} in
  full)
    sed 's/^FROM debian:12.12-slim$/FROM buildpack-deps:bookworm@sha256:7b33840603e93b1a5ce7bcca1ea536e8bfcc2c2916f176a361641678fb125e4a/' lab2/Dockerfile
    ;;
  slim)
    base=debian:trixie-slim@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979
    sed -e "s/^FROM debian:12.12-slim/FROM $base/" \
        -e 's/libpqxx-6.4/libpqxx-7.10/' \
        -e 's/apt-get update \&\&/apt-get update \&\& apt-get -y upgrade \&\&/' lab2/Dockerfile
    ;;
  *) exit 2 ;;
esac

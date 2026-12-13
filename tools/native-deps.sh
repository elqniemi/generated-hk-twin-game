#!/usr/bin/env bash
# Common pinned sources. The caller sets raw and offline after checking tools.
fetch() {
    local url=$1 file="$raw/$2" sha=$3
    if [[ ! -f $file ]]; then
        [[ -z $offline ]] || { echo "Offline cache missing $file" >&2; exit 1; }
        curl --fail --location --proto '=https' --retry 3 --connect-timeout 20 \
            -o "$file.part" "$url"
        echo "$sha  $file.part" | sha256sum --check
        mv "$file.part" "$file"
    fi
    echo "$sha  $file" | sha256sum --check
    tar -xzf "$file" --no-same-owner -C "$raw"
}

fetch https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4 glfw-3.4.tar.gz \
    c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01
fetch https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1 glm-1.0.1.tar.gz \
    9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
fetch https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.tgz glew-2.2.0.tgz \
    d4fc82893cfb00109578d0a1a2337fb8ca335b3ceccf97b97e5cc7f08e4353e1
fetch https://www.libsdl.org/release/SDL2-2.32.10.tar.gz SDL2-2.32.10.tar.gz \
    5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165

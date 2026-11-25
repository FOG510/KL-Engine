# turns every shader in Shaders/ (written in hlsl) into what each GPU reads

set -e
cd "$(dirname "$0")/Shaders"

compile() {
    said=$(glslang "$@" 2>&1) || { echo "$said"; exit 1; }
}

for source in *.hlsl; do
    name="${source%.hlsl}"
    compile -D -V -S vert -e vmain -o "$name.vert.spv" "$source"
    compile -D -V -S frag -e fmain -o "$name.frag.spv" "$source"
    spirv-cross --msl --msl-version 20000 "$name.vert.spv" --output "$name.vert.msl"
    spirv-cross --msl --msl-version 20000 "$name.frag.spv" --output "$name.frag.msl"
    echo "made $name (vertex and fragment, SPIR-V and Metal)"
done
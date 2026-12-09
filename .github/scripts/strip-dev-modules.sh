#!/usr/bin/env bash
# Removes development-only modules (e.g. TL-tester) before a CI build,
# so they are never compiled or shipped in the .vcvplugin packages.
# Each entry is "<source name>:<slug>".
set -euo pipefail

DEV_MODULES=(
  "TL_tester:TL-tester"
)

for entry in "${DEV_MODULES[@]}"; do
  name="${entry%%:*}"
  slug="${entry##*:}"
  echo "Stripping dev-only module ${slug}"

  rm -f "src/${name}.cpp" "res/${name}.svg" "docs/${slug}.md"

  # Drop registration lines (extern Model* ...; p->addModel(...);)
  # -i.bak keeps it portable between GNU sed and BSD sed (macOS).
  sed -i.bak "/model${name}/d" src/plugin.cpp src/plugin.hpp
  sed -i.bak "\#docs/${slug}.md#d" README.md
  rm -f src/plugin.cpp.bak src/plugin.hpp.bak README.md.bak

  # Remove the module entry from the manifest
  jq --arg s "$slug" '.modules |= map(select(.slug != $s))' plugin.json > plugin.json.tmp
  mv plugin.json.tmp plugin.json
done

# Safety check: fail the build if any dev-only module is still referenced
for entry in "${DEV_MODULES[@]}"; do
  name="${entry%%:*}"
  slug="${entry##*:}"
  if grep -rn -e "${name}" -e "${slug}" src plugin.json; then
    echo "ERROR: ${slug} is still referenced after stripping" >&2
    exit 1
  fi
done

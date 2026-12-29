#!/usr/bin/env bash
# Checks that the code follows STRUCTURE.md. Runs as part of ctest.
cd "$(dirname "$0")/.." || exit 1

# Lowest first. An area may include itself and anything before it.
AREAS=(base isolation network storage containers apps remote)

errors=0
problem() {
    echo "$1"
    echo "    Fix: $2"
    errors=$((errors + 1))
}

# Position of an area in the list, or nothing if it isn't one.
level() {
    local i
    for i in "${!AREAS[@]}"; do
        [[ ${AREAS[$i]} == "$1" ]] && echo "$i"
    done
}

while IFS= read -r file; do
    path=${file#src/}
    IFS=/ read -r top area rest <<<"$path"

    # Is the file in the right place?
    case $path in
        main.cpp) ;;
        features/*/*) problem "$file is too deep" "put it directly in src/features/" ;;
        features/*) ;;
        core/*/*/*) problem "$file is too deep" "put it directly in src/core/$area/" ;;
        core/*/*)
            [[ -n $(level "$area") ]] || problem "$file is in an unknown area" "use one of: ${AREAS[*]}"
            ;;
        *) problem "$file is in the wrong place" "move it to src/features/ or src/core/<area>/" ;;
    esac

    # Will it be compiled?
    if [[ $file == *.cpp && $path != main.cpp ]] &&
        ! grep -qE "^[[:space:]]*${file//./\\.}[[:space:]]*\$" CMakeLists.txt; then
        problem "$file is not in CMakeLists.txt" "add it to the matching list at the top"
    fi

    # Header rules
    if [[ $file == *.hpp ]]; then
        grep -q '^#pragma once' "$file" || problem "$file has no #pragma once" "add it near the top"
        ! grep -qE '^[[:space:]]*using namespace' "$file" ||
            problem "$file has 'using namespace'" "write the full name instead"
    fi

    # Include rules
    while IFS= read -r inc; do
        IFS=/ read -r inc_top inc_area rest <<<"$inc"
        if [[ $inc == *.cpp ]]; then
            problem "$file includes $inc" "include the .hpp instead"
        elif [[ $inc != core/*/* && $inc != features/* ]]; then
            problem "$file includes \"$inc\"" "write the path from src/, such as \"core/base/args.hpp\""
        elif [[ $top == core && $inc_top == features ]]; then
            problem "$file is core but includes a feature ($inc)" "move the shared code into core"
        elif [[ $top == features && $inc_top == features ]]; then
            own=${path%.*}
            [[ $inc == "${own%.test}.hpp" ]] ||
                problem "$file includes another feature ($inc)" "move the shared code into core"
        elif [[ $top == core && $inc_top == core ]]; then
            from=$(level "$area")
            to=$(level "$inc_area")
            if [[ -n $from && -n $to && $to -gt $from ]]; then
                problem "$file is in $area but includes $inc_area, which is above it" \
                    "move the shared code down, or move this part up"
            fi
        fi
    done < <(sed -nE 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*"([^"]+)".*/\1/p' "$file")
done < <(find src -type f \( -name '*.cpp' -o -name '*.hpp' \) | sort)

if ((errors > 0)); then
    echo
    echo "$errors problem(s). The rules are in STRUCTURE.md."
    exit 1
fi
echo "Structure OK"

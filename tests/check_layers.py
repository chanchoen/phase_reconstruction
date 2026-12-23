#!/usr/bin/env python3
"""Enforces the layer dependency contract by scanning #include directives.

Allowed include directions (a layer may include itself and the listed layers):
  domain         -> common
  core           -> domain, common
  application    -> core, domain, common
  infrastructure -> core, domain, common
  adapters       -> (everything)

Tiers inside core (docs/conventions/cpp_architecture.md §4.1): a tier includes itself and
  util          -> (nothing else)
  geometry      -> util
  ports         -> (nothing else)
  io            -> util, geometry
  cache         -> util, geometry, io
  module        -> util, geometry, ports, io, cache
  visualization -> util, geometry, module
  core/ports/stage -> not wrapped_external/usd_include.h, pxr/ (Stage rules are tested without USD)

Units inside core/module (cpp_architecture.md §2): stage is the base and includes no other unit;
  input <- reconstruction <- spatial_graph <- {relation_graph, simulation}; relation_graph and
  simulation do not include each other

Rule inside infrastructure (cpp_architecture.md §6.2, cpp_conventions.md C3):
  an #if/#elif/#ifdef/#ifndef on _WIN32 or __APPLE__ only in infrastructure/platform/ and
  infrastructure/rendering/<backend>/platform/ (wrapped_external/ is outside the layers)

Third-party headers (cpp_conventions.md C1): a layer includes <...> headers of the C and C++
  standard library only; every other library comes through a wrapped_external/<name>_include.h
  header, and OS headers (<unistd.h>, <windows.h>, ...) only in infrastructure/platform/{posix,windows}

Console output (cpp_conventions.md C18): std::cout, std::cerr, std::clog, printf, fprintf and
  puts only in infrastructure/logging/log_sink_with_console.cc, the console implementation of the
  log port; everything else writes core::ports::LogSink messages

Rules inside infrastructure (cpp_architecture.md §8.1): rendering -> splat -> vulkan and
  sfm -> vulkan; inside infrastructure/vulkan (loader < device < memory < command < pipeline <
  render_graph = runtime < compute) and infrastructure/rendering/vulkan (frame < surface < mesh =
  point_cloud = scene_drawing < splat < overlays = picking = capture < viewport) a folder includes
  only folders of a lower rank

Function bodies in headers (cpp_conventions.md C47): a header declares, every definition is
  in the .cc; `= default` and `= delete` are not bodies, and templates and constexpr functions
  stay in the header because they must

Anonymous namespaces (cpp_conventions.md C45): none in cpp/src outside adapters/c_api (C17) and
  none in cpp/test; helpers are private class members in sources and file-local static functions
  in tests

Top-level structs (cpp_conventions.md C47, C50, C51): none outside the layout records
  (*_gpu_types.h, *_kernels.h, vulkan_function_table.h, the C API header); a type that crosses a
  class boundary is a class and a helper of one class is its private nested struct

Run from the repository root. Exits non-zero and prints each violation as
`path:line: <rule>` with the reason and where the code should go instead.
"""

import pathlib
import re
import sys

kLayers = [
    "common",
    "domain",
    "core",
    "application",
    "infrastructure",
    "adapters",
]

kAllowed = {
    "common": {"common"},
    "domain": {"domain", "common"},
    "core": {"core", "domain", "common"},
    "application": {"application", "core", "domain", "common"},
    "infrastructure": {"infrastructure", "core", "domain", "common"},
    "adapters": set(kLayers),
}

# (source folder prefix, forbidden include prefixes, reason and alternative)
kFolderRules = [
    (
        "core/ports/stage/",
        ("wrapped_external/usd_include.h", "pxr/"),
        "Stage interfaces are tested without USD; USD stays in infrastructure/usd "
        "(cpp_architecture.md §1)",
    ),
    (
        "infrastructure/vulkan/",
        ("infrastructure/rendering/", "infrastructure/splat/", "infrastructure/sfm/"),
        "the Vulkan base serves drawing, training and SfM and depends on none of them "
        "(rendering -> splat -> vulkan, sfm -> vulkan; cpp_architecture.md §8.1)",
    ),
    (
        "infrastructure/splat/",
        ("infrastructure/rendering/",),
        "Gaussian GPU compute is shared by training and the viewport; the viewport depends on it, "
        "not the other way (rendering -> splat -> vulkan; cpp_architecture.md §8.1)",
    ),
]

# Tiers inside core (cpp_architecture.md §4.1): tier -> the other tiers it may include.
kCoreTiers = {
    "util": set(),
    "geometry": {"util"},
    "ports": set(),
    "io": {"util", "geometry"},
    "cache": {"util", "geometry", "io"},
    "module": {"util", "geometry", "ports", "io", "cache"},
    "visualization": {"util", "geometry", "module"},
}

# Where code that a tier may not include goes instead (the way out of each tier violation).
kCoreTierWayOut = {
    "util": "util holds small non-math helpers that every tier uses and includes only util; move "
            "the helper's dependency into util or the helper up to the tier that needs it",
    "geometry": "geometry computes values from values; a calculator that needs a port, file IO, a "
                "cache or a unit rule is a rule or flow and belongs in core/module/<unit>, a "
                "non-math helper every tier uses in core/util",
    "ports": "ports take and return domain types only; move the shared value type to domain/",
    "io": "io reads and writes formats from values; move the computation it needs down to "
          "core/geometry (math) or core/util (non-math helper), or let the caller in core/module "
          "do it",
    "cache": "a cache stores what util, geometry and io produce; move the computation down to one "
             "of them or let the owning flow in core/module do it",
    "module": "module never includes visualization; move what both need down to core/geometry "
              "(math), core/util or the lowest module unit that uses it",
    "visualization": "visualization draws from values; take the value from a core/module value "
                     "class, never from ports, io or cache",
}

# Units inside core/module (cpp_architecture.md §2): unit -> the other units it may include.
kModuleUnits = {
    "stage": set(),
    "input": {"stage"},
    "reconstruction": {"stage", "input"},
    "spatial_graph": {"stage", "input", "reconstruction"},
    "relation_graph": {"stage", "input", "reconstruction", "spatial_graph"},
    "simulation": {"stage", "input", "reconstruction", "spatial_graph"},
}
kModuleUnitOrder = ("stage is the base; input <- reconstruction <- spatial_graph <- "
                    "{relation_graph, simulation}")

kIncludePattern = re.compile(r'^\s*#include\s+["<]([^">]+)[">]')

# OS branches: a preprocessor condition that names an OS macro.
kOsConditionPattern = re.compile(r"^\s*#\s*(if|elif|ifdef|ifndef)\b.*\b(_WIN32|__APPLE__)\b")
kOsBranchLayer = "infrastructure/"
kOsBranchFolders = re.compile(r"^infrastructure/(platform|rendering/[^/]+/platform)/")


def OsBranchViolation(relative: str, line: str):
    if not relative.startswith(kOsBranchLayer) or kOsBranchFolders.match(relative):
        return None
    match = kOsConditionPattern.match(line)
    if match is None:
        return None
    return (
        f"infrastructure may branch on {match.group(2)} only in platform/{{posix,windows}} or "
        "rendering/<backend>/platform/; call platform::current::<Class> (current_platform.h) or "
        "use a PHASE_HAS_* feature macro (cpp_architecture.md §6.2)"
    )


kStandardHeaders = set("""
algorithm any array atomic barrier bit bitset cassert cctype cerrno cfenv cfloat charconv chrono
cinttypes climits clocale cmath codecvt compare complex concepts condition_variable coroutine csetjmp
csignal cstdarg cstddef cstdint cstdio cstdlib cstring ctime cuchar cwchar cwctype deque exception
execution expected filesystem format forward_list fstream functional future initializer_list iomanip
ios iosfwd iostream istream iterator latch limits list locale map memory memory_resource mutex new
numbers numeric optional ostream queue random ranges ratio regex scoped_allocator semaphore set
shared_mutex source_location span sstream stack stdexcept stop_token streambuf string string_view
syncstream system_error thread tuple type_traits typeindex typeinfo unordered_map unordered_set
utility valarray variant vector version
assert.h stddef.h stdint.h stdio.h stdlib.h string.h math.h
""".split())
kOsHeaderFolders = re.compile(r"^infrastructure/platform/(posix|windows)/")


def ThirdPartyViolation(relative: str, line: str, target: str):
    if not line.lstrip().startswith("#include <") or target in kStandardHeaders:
        return None
    if kOsHeaderFolders.match(relative):
        return None
    return (
        f"<{target}> is not a standard library header: include it through a "
        "wrapped_external/<name>_include.h header (the one entry for each third-party library), "
        "or, for an OS header, move the code to infrastructure/platform/{posix,windows} "
        "(cpp_conventions.md C1, C3)"
    )


kConsoleOutputPattern = re.compile(
    r"\bstd::(cout|cerr|clog|wcout|wcerr)\b|(?<![\w:])(std::)?(printf|fprintf|puts|fputs|vprintf)\s*\(")
kConsoleOutputFile = "infrastructure/logging/log_sink_with_console.cc"


def ConsoleOutputViolation(relative: str, line: str):
    if relative == kConsoleOutputFile or relative.startswith("wrapped_external/"):
        return None
    stripped = line.split("//", 1)[0]
    if kConsoleOutputPattern.search(stripped) is None:
        return None
    return (
        "the engine has no console output and no global logger: write a "
        "core::ports::LogSink message (Session::Log, or the executable's "
        "infrastructure::logging::LogSinkWithConsole) instead (cpp_conventions.md C18)"
    )


# Folder ranks inside the two Vulkan trees (cpp_architecture.md §8.1): a folder includes only
# folders of a lower rank; the folders of one rank may not include each other.
kVulkanTrees = {
    "infrastructure/vulkan/": {
        "loader": 0,
        "device": 1,
        "memory": 2,
        "command": 3,
        "pipeline": 4,
        "render_graph": 5,
        "runtime": 5,
        "compute": 6,
    },
    "infrastructure/rendering/vulkan/": {
        "frame": 0,
        "surface": 1,
        "mesh": 2,
        "point_cloud": 2,
        "scene_drawing": 2,
        "splat": 3,
        "overlays": 4,
        "picking": 4,
        "capture": 4,
        "viewport": 5,
    },
}


def VulkanFolderViolation(relative: str, target: str):
    for prefix, order in kVulkanTrees.items():
        if not relative.startswith(prefix) or not target.startswith(prefix):
            continue
        if target.startswith(prefix + "shaders/"):
            return None
        source_parts = relative[len(prefix):].split("/")
        target_parts = target[len(prefix):].split("/")
        source_folder = source_parts[0] if len(source_parts) > 1 else ""
        target_folder = target_parts[0] if len(target_parts) > 1 else ""
        if source_folder not in order or target_folder not in order:
            unknown = source_folder if source_folder not in order else target_folder
            return (
                f"{prefix}{unknown or '(root)'} is not a folder of this tree: move the file into "
                f"one of {', '.join(order)}, or add the folder to cpp_architecture.md §8.1 and to "
                "kVulkanTrees together"
            )
        if source_folder == target_folder or order[target_folder] < order[source_folder]:
            return None
        return (
            f"{prefix}{source_folder} may not include {prefix}{target_folder}: a folder includes "
            "only folders of a lower rank (cpp_architecture.md §8.1)"
        )
    return None


def CoreTierViolation(relative: str, target: str):
    if not relative.startswith("core/") or not target.startswith("core/"):
        return None
    source_tier = relative.split("/")[1]
    target_tier = target.split("/")[1]
    if source_tier not in kCoreTiers or target_tier not in kCoreTiers:
        unknown = source_tier if source_tier not in kCoreTiers else target_tier
        return (
            f"core/{unknown} is not a core tier ({', '.join(kCoreTiers)}): move the file into one "
            "of them, or add the tier to cpp_architecture.md §4.1 and to kCoreTiers together"
        )
    if target_tier == source_tier or target_tier in kCoreTiers[source_tier]:
        return None
    allowed = ", ".join(sorted(kCoreTiers[source_tier])) or "no other tier"
    return (
        f"core/{source_tier} may not include core/{target_tier} (core/{source_tier} includes "
        f"{allowed}; cpp_architecture.md §4.1): {kCoreTierWayOut[source_tier]} "
        "(cpp_architecture.md §4.2)"
    )


def ModuleViolation(relative: str, target: str):
    if not relative.startswith("core/module/") or not target.startswith("core/module/"):
        return None
    source_parts = relative.split("/")
    target_parts = target.split("/")
    if len(source_parts) < 4 or len(target_parts) < 4:
        return (
            f"{relative if len(source_parts) < 4 else target} is not inside a unit: put every "
            f"core/module file in core/module/<unit>/ ({', '.join(kModuleUnits)}; "
            "cpp_architecture.md §2, §4.2)"
        )
    source_unit = source_parts[2]
    target_unit = target_parts[2]
    if source_unit not in kModuleUnits or target_unit not in kModuleUnits:
        unknown = source_unit if source_unit not in kModuleUnits else target_unit
        return (
            f"core/module/{unknown} is not a unit ({', '.join(kModuleUnits)}): move the code into "
            "one of those units, or add the unit to cpp_architecture.md §2 and to kModuleUnits "
            "together"
        )
    if target_unit == source_unit or target_unit in kModuleUnits[source_unit]:
        return None
    return (
        f"core/module/{source_unit} may not include core/module/{target_unit} (unit order: "
        f"{kModuleUnitOrder}; cpp_architecture.md §2): move what both units need down to the "
        "lower unit (stage is the lowest), or to core/geometry when it is math "
        "(cpp_architecture.md §4.2)"
    )


kLayoutRecordFiles = re.compile(
    r"(_gpu_types\.h|_kernels\.h|/vulkan_function_table\.h|^adapters/c_api/include/phase_c_api\.h)$")
kTopLevelStructPattern = re.compile(r"^struct\s+\w+\b(?!::)[^;\n]*$", re.MULTILINE)
kAnonymousNamespacePattern = re.compile(r"^namespace\s*\{", re.MULTILINE)
kAnonymousNamespaceFolder = "adapters/c_api/"
kHeaderBodyExemptFiles = re.compile(r"^wrapped_external/")
# A definition at namespace or class member indentation: text without ';', '{' or '}' up to a
# ')' that is followed by the opening brace of a body.
kMemberBodyPattern = re.compile(r"^(?:  )?[A-Za-z~][^;{}]*\)[^;{}=]*\{", re.MULTILINE)
kStatementWords = ("if", "for", "while", "switch", "catch", "else", "do", "return")

kHeaderBodyRule = (
    "function body in a header: declare the function in the .h and move its definition to the "
    ".cc (cpp_conventions.md C47); only templates and constexpr functions stay in the header"
)

kAnonymousNamespaceRule = (
    "anonymous namespace (cpp_conventions.md C45; only adapters/c_api may have one, C17): in a "
    "source, make its helpers, helper types and constants private members of the class, declared "
    "in the header; in a test, make helpers file-local static functions, give helper types a "
    "test-specific name and constants a class or fixture owner (C64)"
)

kTopLevelStructRule = (
    "top-level struct outside the layout records (cpp_conventions.md C47, C50, C51): make a type "
    "that crosses a class boundary a class with accessors, and a helper of one class its private "
    "nested struct"
)


def HeaderBodyViolations(relative: str, text: str):
    """Returns (line number, rule) for each function body in a header outside the exemptions."""
    if not relative.endswith(".h") or kLayoutRecordFiles.search(relative) or \
            kHeaderBodyExemptFiles.search(relative):
        return []
    violations = []
    for match in kMemberBodyPattern.finditer(text):
        found = match.group(0)
        line_start = text.rfind("\n", 0, match.start() - 1) + 1
        previous_line = text[line_start:match.start()].strip()
        words = found.strip().split()
        if "constexpr" in found or found.lstrip().startswith("template") or \
                previous_line.startswith("template") or words[0].rstrip("({") in kStatementWords:
            continue
        violations.append((text.count("\n", 0, match.start()) + 1, kHeaderBodyRule))
    return violations


def AnonymousNamespaceViolations(text: str):
    """Returns the line number of each anonymous namespace."""
    return [
        text.count("\n", 0, match.start()) + 1
        for match in kAnonymousNamespacePattern.finditer(text)
    ]


def TopLevelStructViolations(relative: str, text: str):
    """Returns the line number of each top-level struct outside the layout records."""
    if kLayoutRecordFiles.search(relative):
        return []
    return [
        text.count("\n", 0, match.start()) + 1
        for match in kTopLevelStructPattern.finditer(text)
    ]


def Main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent / "src"
    violations = []
    for path in sorted(root.rglob("*")):
        if path.suffix not in {".h", ".cc", ".mm"}:
            continue
        relative = path.relative_to(root).as_posix()
        layer = relative.split("/")[0]
        if layer not in kAllowed:
            continue
        text = path.read_text(encoding="utf-8")
        for line_number in TopLevelStructViolations(relative, text):
            violations.append(f"{path}:{line_number}: {kTopLevelStructRule}")
        if not relative.startswith(kAnonymousNamespaceFolder):
            for line_number in AnonymousNamespaceViolations(text):
                violations.append(f"{path}:{line_number}: {kAnonymousNamespaceRule}")
        for line_number, body_problem in HeaderBodyViolations(relative, text):
            violations.append(f"{path}:{line_number}: {body_problem}")
        for line_number, line in enumerate(text.splitlines(), start=1):
            console_problem = ConsoleOutputViolation(relative, line)
            if console_problem is not None:
                violations.append(f"{path}:{line_number}: {console_problem}")
            os_problem = OsBranchViolation(relative, line)
            if os_problem is not None:
                violations.append(f"{path}:{line_number}: {os_problem}")
            match = kIncludePattern.match(line)
            if match is None:
                continue
            target = match.group(1)
            target_layer = target.split("/")[0]
            where = f"{path}:{line_number}"
            third_party_problem = ThirdPartyViolation(relative, line, target)
            if third_party_problem is not None:
                violations.append(f"{where}: {third_party_problem}")
            if (
                line.lstrip().startswith('#include "')
                and target_layer in kLayers
                and target_layer not in kAllowed[layer]
            ):
                violations.append(
                    f"{where}: {layer} may not include {target} ({layer} includes only "
                    f"{', '.join(sorted(kAllowed[layer]))}; cpp_architecture.md §1): move the "
                    f"shared code down to a layer both may include, or let {layer} depend on a "
                    "core/ports interface that the outer layer implements"
                )
            for prefix, forbidden, reason in kFolderRules:
                if relative.startswith(prefix) and target.startswith(tuple(forbidden)):
                    violations.append(
                        f"{where}: {prefix.rstrip('/')} may not include {target}: {reason}"
                    )
            tier_problem = CoreTierViolation(relative, target)
            if tier_problem is not None:
                violations.append(f"{where}: {tier_problem}")
            module_problem = ModuleViolation(relative, target)
            if module_problem is not None:
                violations.append(f"{where}: {module_problem}")
            vulkan_problem = VulkanFolderViolation(relative, target)
            if vulkan_problem is not None:
                violations.append(f"{where}: {vulkan_problem}")
    test_root = pathlib.Path(__file__).resolve().parent
    for path in sorted(test_root.rglob("*")):
        if path.suffix not in {".h", ".cc"}:
            continue
        for line_number in AnonymousNamespaceViolations(path.read_text(encoding="utf-8")):
            violations.append(f"{path}:{line_number}: {kAnonymousNamespaceRule}")
    for violation in violations:
        print(violation)
    if violations:
        print(f"layer contract: {len(violations)} violation(s); fix each place as its line "
              "says (cpp_architecture.md §1, cpp_conventions.md §24)", file=sys.stderr)
        return 1
    print("layer contract: OK")
    return 0


if __name__ == "__main__":
    sys.exit(Main())

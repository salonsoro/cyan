![Cyan's logo](./Logo.png)

Cyan is a modern C++26 project built around three core principles: **safety, performance, and ergonomics**.

Leveraging the latest language features and novel safety mechanisms, Cyan pushes the boundaries of high-performance systems programming, delivering a robust and expressive programming experience without compromising execution speed, correctness, or developer control.

See [Safety](./Safety.md) for more details about how to use the safety mechanisms, and [Safety's mechanism](./SafetyUnderlying.md) to know about its underlying mechanism.

---

## AI Assistance

AI tools were used throughout the development of Cyan as an auxiliary resource.

All of the implementation remain the responsibility of the author. AI-generated content went mostly to the logo and the documentation platform. AI-generated suggestions were used for the development of the markdown documents in order to make the writing more formal and appealing to a general public. All of the AI-generated content or suggestions were carefully reviewed by the author to maintain a cohesive ecosystem.

---

## Design Philosophy

### Safety

Cyan is designed with safety as a first-class concern. Memory safety, type safety, and well-defined behavior are enforced at compile-time through novel safety mechanisms and careful API design. Undefined behavior is considered a defect, never an acceptable engineering trade-off.


### Performance

No trade-off. No compromise. Just performance, engineered to be safe.

Cyan demonstrates that high-performance systems programming does not need to sacrifice memory safety, correctness, or developer control. You shouldn't have to choose between writing fast software and writing safe software. With Cyan, you can demand both.


### Ergonomics

Good software should be a pleasure to use. Cyan prioritizes clean, expressive APIs, clear error messages, and a smooth developer experience from first build to production deployment.

---

## Requirements

### Compilers

Cyan requires a compiler with C++26 support. The following compilers are guaranteed to compile:

| Compiler | Minimum Version |
|----------|-----------------|
| Clang    | 23+             |
| GCC      | 16+             |
| MSVC     | 19.52+          |

If other compilers (including older versions of the compilers listed above) happen to work with Cyan, that is great, but we won't guarantee support for those.


### Build System

| Tool  | Minimum Version |
|-------|-----------------|
| CMake | 3.30+           |

---

## Getting Started

### Dollar sign in identifiers

When using DSLs that heavily depend on macros, code commonly gets polluted with uppercase identifiers and prefixes, making it harder to distinguish regular identifiers & constructs from DSL-specific syntax.

Cyan uses the dollar sign (`$`) as a dedicated prefix for its macros, taking advantage of its ability to provide a visually distinct identifier namespace.

This approach offers several advantages:

- **Improved readability:** DSL invocations become immediately recognizable, allowing developers to distinguish them from ordinary functions, types, and other language constructs at a glance.
- **Reduced visual noise:** By avoiding uppercase identifiers and verbose prefixes, Cyan maintains a consistent naming style throughout its interfaces and implementations.
- **Reduced name collisions:** Using a distinct identifier namespace makes accidental collisions between macro names and ordinary C++ identifiers less likely.

The dollar sign is particularly suitable for this purpose because it is concise, visually distinctive, and already widely supported in identifiers by major C++ implementations. Furthermore, since macro identifiers are eliminated during preprocessing, their use of `$` does not generally introduce the same linker and target-toolchain concerns that may arise from identifiers surviving into generated object code.

Ultimately, this convention provides Cyan with a dedicated, easily recognizable namespace for its macros, reducing naming conflicts and visual ambiguity while preserving the readability and consistency expected from modern C++ code.

See [$identifiers](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4234r2.html) for more info.


### GCC `-Wshadow` Compatibility

When `$unreliable` is used, you may have to manually disable GCC shadowing in order for it to work without warnings/errors.

See [this GCC bug report](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=129149) to know the details and track the state of the bug.


### Clone

```bash
git clone https://github.com/salonsoro/cyan.git
cd cyan
```


### Build

To integrate Cyan into your project, do the following:

```cmake
target_link_libraries(your_target PRIVATE Cyan::Cyan)
```

Now you can include Cyan as an standalone header in `source/single-header/cyan.hpp`, or use the independent headers properly distribute among `source`.

Then, to build with the tests enabled, invoke CMake in the following way:

```bash
cmake -B Build/{Debug|Release} -S . -G Ninja -D BUILD_TESTING=On -D CMAKE_BUILD_TYPE={Debug|Release}
cmake --build Build/{Debug|Release} --target CYAN_RUN_TESTS
```

And to build with the benchmarking enabled, invoke CMake in the following way:

```bash
cmake -B Build/{Debug|Release} -S . -G Ninja -D BUILD_BENCHMARKING=On -D CMAKE_BUILD_TYPE={Debug|Release}
cmake --build Build/{Debug|Release} --target CYAN_RUN_BENCHMARKS
```

You can also enable both testing and benchmarking:

```bash
cmake -B Build/{Debug|Release} -S . -G Ninja -D BUILD_TESTING=On -D BUILD_BENCHMARKING=On -D CMAKE_BUILD_TYPE={Debug|Release}
cmake --build Build/{Debug|Release} --target CYAN_RUN_TESTS
cmake --build Build/{Debug|Release} --target CYAN_RUN_BENCHMARKS
```

---

## Documentation

If online, visit the following website: https://salonsoro.github.io/cyan/.

Otherwise, the `docs` folder contains a vanilla JavaScript & HTML5/CSS3 web platform with extensive documentation on all the features.

If something is not documented, it's not meant to be used.

If the documentation page has 0 features, import the JSON API reference at `docs/cyan-api-reference.json`.

---

## Testing

Every feature was validated through the CI pipeline.

When `BUILD_TESTING` is enabled, every documented feature is thoroughly tested.

The tests also showcase how the features are meant to be used.

See the `test` folder to observe the test implementations.

---

## Benchmarking

When `BUILD_BENCHMARKING` is enabled, every feature that has a potential run-time impact, will be thoroughly benchmarked.

You can open `benchmark/index.html` to analyze the generated charts.

See the `benchmark` folder to observe the benchmarking implementations.

---

## Contact

[Email me](mailto:salonsorocpp26@gmail.com) or contact me via [LinkedIn](https://www.linkedin.com/in/samuel-alonso-rodr%C3%ADguez-0b29a5364/) or [Reddit](https://www.reddit.com/user/evermore_cpp/).

---

## Commercial: Want to hire our services and/or acquire the full Cyan framework?

See [COMMERCIAL LICENSE](./COMMERCIAL_LICENSE.md) for details.
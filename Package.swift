// swift-tools-version: 6.0
import PackageDescription

let package = Package(
  name: "PDAEmu-Core",
  platforms: [.iOS(.v17), .macOS(.v14)],
  products: [.library(name: "CPsion", targets: ["CPsion"])],
  targets: [
    .target(
      name: "CPsion",
      cxxSettings: [
        // The emulator is far too slow without optimisation.
        .unsafeFlags(["-O3", "-w"])
      ])
  ],
  cxxLanguageStandard: .cxx17
)

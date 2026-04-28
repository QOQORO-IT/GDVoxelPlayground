# Voxel Playground

![Banner Image](https://github.com/JorisAR/GDVoxelPlayground/blob/main/banner.png?raw=true)

This project implements a cellular automata voxel playground, rendered using ray marching.

## Features

- A ray marcher optimized using a brick map.
- Cellular automata with multiple materials.
- **New:** standalone C++ + Emscripten WebGL2 demo that builds to WASM and can be deployed to GitHub Pages.

## Getting Started

### Native extension installation
- Note, it has only been tested for Windows 11.
- Build the source using scons to your target platforms.
- Move the contents of the addons folder to the addons folder in your project.

### Web (WASM + WebGL2) demo
1. Install [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html).
2. Build the demo:
   ```bash
   cd web_demo
   ./build.sh
   ```
3. Serve locally (example):
   ```bash
   python3 -m http.server 8080
   ```
4. Open `http://localhost:8080/demo.html`.

The demo renders a procedural voxel-like ray-marched scene from C++ shaders running through WebAssembly.

## GitHub Pages demo deployment

A workflow is provided at `.github/workflows/web-demo-pages.yml`.

- It compiles `web_demo/main.cpp` with Emscripten.
- Publishes generated `demo.js` + `demo.wasm` + HTML to GitHub Pages.

To enable it in your repository:
1. Push this branch to `main` (or update workflow branch filter).
2. In GitHub repository settings, ensure **Pages** is configured for **GitHub Actions**.
3. Run the workflow manually via **Actions** tab or trigger by push.

Your demo will be available at:
`https://<your-user-or-org>.github.io/<repo-name>/`

## Usage

- Please refer to the Godot demo scene to see how to use the full system.
- Use `web_demo` for a lightweight browser demo.

## Contributing

Contributions are welcome! Please fork the repository and submit a pull request.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

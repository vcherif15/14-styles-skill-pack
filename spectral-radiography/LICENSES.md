# Licences

- **This skill** (instructions, engine, starter): made by Pixel Lessons. You may use, change and share it, and the films you make with it are yours. Please keep this file with copies.
- **The skeleton** in `engine/human.rig` is made from BodyParts3D: "BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0 International". Source and licence: https://dbarchive.biosciencedbc.jp/en/bodyparts3d/lic.html (page dated 2025/02/27, checked in December 2026). We changed it: fewer triangles, joints added, a closed and smoothed body outline that can bend, a smoothed and filled heart, an estimated wall thickness for the bones. **Put the credit line into the description of every film that shows it.** Older copies of the same data on other sites are marked CC BY-SA 2.1 Japan; the ones here come under the terms above.
- **Absorption numbers** of the materials: mass attenuation coefficients at 60 keV from the NIST tables (Hubbell and Seltzer), times ordinary densities. Rounded; materials without an own NIST table are estimates.
- **Walking angles** in `Human::walk`: our own smooth curves in the range that gait textbooks print for ordinary adult walking. Not a recording.
- **stb_image, stb_image_write, stb_truetype** by Sean Barrett and contributors: public domain or MIT, see the end of each file in `engine/third_party/`.
- **Fonts:** Anton, DM Serif Display, Barlow Semi Condensed and Courier Prime, all under the SIL Open Font License 1.1. The licence texts are in `engine/fonts/`.
- **Learned from:** C++ 3D Styles by Peter Gostev (github.com/petergpt/cpp-3d-styles, MIT licence), a collection of rendering recipes. The code here is our own.

Things you add to a film (scans, photos, 3D models, motion capture, music, voices) have their own licences. List them in your `credits.md`. The pictures this skill makes are illustrations, not medical images.

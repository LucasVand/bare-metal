# Agent guidance

## Comments and documentation

Write source comments, API documentation, and project documentation so readers can understand the behavior without consulting a hardware manual or another external reference.

- Do not cite a manual, TRM, page, or section in comments or project documentation, and do not use phrases such as “see the manual” as a substitute for explaining the behavior.
- When documenting hardware-specific behavior, include the relevant chip/peripheral context, register offset or address when useful, field names and bit positions, access semantics, ordering or initialization requirements, and important limits or side effects.
- Explain what callers must do and what the hardware does, including distinctions such as read-only status, write-one-to-clear flags, and write-triggered strobes. Do not leave those details implicit in a register name.
- Keep explanations self-contained and precise. Include only details needed to understand or safely use the code; avoid duplicating unrelated register descriptions.
- Consult authoritative hardware documentation during development when needed, but express verified facts directly in the code or project documentation rather than directing readers back to that source.
- If a behavior, encoding, or guarantee is not specified or verified, say so explicitly instead of guessing.

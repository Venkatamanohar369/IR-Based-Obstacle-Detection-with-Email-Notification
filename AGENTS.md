# AGENTS.md — Permanent Instructions for AI Coding Agents

This file defines mandatory rules for any AI coding agent or contributor working in this repository.

## 1. Documentation Synchronization Rule

- **Read first:** Always read `PROJECT_MASTER.md` before making any changes.
- **Preserve original objective & architecture:** Maintain the original project objective, dual-controller architecture, and historical record.
- **Update `PROJECT_MASTER.md` in the same task:** Whenever code, hardware, architecture, configuration, testing, or documentation changes, review and update `PROJECT_MASTER.md` (including its **Chronological Change History**) in the same task.
- **Update `README.md`:** Update `README.md` whenever project functionality, repository structure, or setup instructions change.
- **Keep firmware organized independently:** Keep Arduino Uno and NodeMCU ESP8266 firmware in separate, clearly named folders under `code/`.

If a change does not require modifying `PROJECT_MASTER.md`, explicitly state in your final response that `PROJECT_MASTER.md` was reviewed and no update was necessary.

## 2. Verification, Provenance & Honesty Standards

- **Verify before documenting:** Inspect actual source code, dependencies, and tool outputs before updating documentation.
- **Verify dependencies & compilation:** Run available compilation/lint checks whenever possible; never report an unperformed build as successful.
- **Distinguish original code from new implementations:** Clearly label recovered/original firmware vs. corrected vs. newly written implementations; never silently replace original code.
- **Never claim untested hardware functionality as verified:** Do not state that physical hardware testing passed unless actual evidence or execution was observed.
- **Preserve original history:** Never delete or silently overwrite original project evidence (`abstract/abstract.txt`, `report/project_report.docx`, `images/`, `video/video.txt`) without explicit justification.

## 3. Security & Credential Hygiene

- **Never hardcode real credentials:** Do not commit or write real Wi-Fi SSIDs/passwords, Gmail App Passwords, SMTP credentials, API keys (e.g., ThingSpeak), or bot tokens into tracked source files or documentation.
- **Never expose private information in media or docs:** Ensure screenshots, images, reports, and text files do not leak personal emails, passwords, or tokens.
- **Use placeholders and templates:** Reference `code/secrets.example.h` and keep actual `secrets.h` / `config.h` / `.env` files listed in `.gitignore`.

## 4. Git & Publishing Restrictions

- **Never push, commit, publish, release, or deploy** to GitHub or any remote repository without explicit authorization from the repository owner.

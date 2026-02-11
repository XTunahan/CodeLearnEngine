# Architecture

CodeLearnEngine follows a layered architecture to keep UI orchestration, domain rules, and external integrations cleanly separated.

## High-Level View

```mermaid
flowchart LR
  UI["QML Screens"] --> P["Presentation Controllers"]
  P --> D["Domain Logic"]
  P --> I["Infrastructure Services"]
  I --> API["Provider APIs"]
  I --> CFG["Config JSON + OS Keychain"]
```

## Layer Responsibilities

### 1) Presentation Layer (`src/presentation`, `include/presentation`)

Primary classes:
- `SettingsController`
- `AppController`
- `ReviewController`

Responsibilities:
- Expose UI state via `Q_PROPERTY`
- Validate user input and gate invalid requests
- Start/cancel async network operations
- Persist settings and usage counters through repository APIs
- Surface provider/network/parser errors in UI-friendly messages

Non-goals:
- No provider-specific HTTP/JSON logic
- No business scoring rules

### 2) Domain Layer (`src/domain`, `include/domain`)

Primary classes:
- `PromptBuilder`
- `ReviewScoringPolicy`
- `Types`

Responsibilities:
- Build generation/review prompts from user request data
- Apply deterministic score adjustment safeguards
- Define provider enums and shared request/response structs

Constraints:
- No Qt network usage
- No persistence or keychain access

### 3) Infrastructure Layer (`src/infrastructure`, `include/infrastructure`)

Primary classes:
- `ProviderClient`
- `ProviderParsers`
- `ModelDiscoveryService`
- `SettingsRepository`

Responsibilities:
- Build provider-specific HTTP requests
- Parse provider-specific JSON responses and model lists
- Read/write config JSON
- Read/write provider secrets via QtKeychain (non-Ollama providers)

## Runtime Flows

### Task Generation Flow

```mermaid
sequenceDiagram
  participant UI as QML
  participant A as AppController
  participant D as PromptBuilder
  participant C as ProviderClient
  participant P as Provider API
  participant R as ProviderParsers

  UI->>A: generateTask(language, level, topic)
  A->>A: validate settings + inputs
  A->>D: build generation prompts
  A->>C: build and send request
  C->>P: POST /chat endpoint
  P-->>C: JSON response
  C-->>A: raw payload
  A->>R: parse provider payload
  R-->>A: text + token usage
  A-->>UI: generatedTaskText + usage properties
```

### Review Flow

```mermaid
sequenceDiagram
  participant UI as QML
  participant V as ReviewController
  participant D as PromptBuilder
  participant C as ProviderClient
  participant P as Provider API
  participant R as ProviderParsers
  participant S as ReviewScoringPolicy

  UI->>V: reviewSolution(task, solution, language, difficulty)
  V->>V: validate settings + inputs
  V->>D: build review prompts
  V->>C: build and send request
  C->>P: POST /chat endpoint
  P-->>C: JSON response
  C-->>V: raw payload
  V->>R: parse textual review / score JSON
  V->>S: adjustScore(task, solution, language, score)
  V-->>UI: feedbackText + adjusted score
```

## Configuration and Secrets

- App settings are stored in `config.local.json` under Qt `AppConfigLocation`.
- For OpenAI/OpenRouter/Gemini, secrets are stored in OS keychain using QtKeychain.
- For Ollama, endpoint URL is stored in config JSON (not treated as secret).
- Numeric statistics are clamped to non-negative values during load/save.

## Dependency Rules

- `presentation` may depend on `domain` and `infrastructure`.
- `infrastructure` may depend on `domain` types.
- `domain` must remain independent of `presentation` and `infrastructure`.
- QML only communicates with controller interfaces (`Q_PROPERTY`, `Q_INVOKABLE`, signals).

## Error Handling Strategy

- Input validation failures return immediate user-facing messages.
- Network/provider failures include provider context and status information when available.
- Parsing failures preserve clipped response payloads for easier diagnosis.
- In-flight request cancellation is explicit to avoid stale updates.

## Test Coverage (Current)

- Prompt construction sanity checks
- Score policy guardrail behavior
- Settings repository roundtrip and clamping
- Controller input validation paths
- Controller construction smoke tests

Current tests live in:
- `tests/unit/all_tests.cpp`

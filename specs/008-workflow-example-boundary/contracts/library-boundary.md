# Library Boundary Contract

## Responsibilities

`cme_editor_core`, `cme_editor_ui_module`, and `cme_runtime_core` provide reusable, domain-neutral contracts and infrastructure. They may contain registries, lifecycle management, graph editing, validation plumbing, orchestration, persistence, catalog, transport, and generic adapters.

The example/application layer provides workflow and business behavior, including process definitions, handlers, sample providers, workflow validation rules, manifests, fixtures, domain protobufs, and example documentation.

## Forbidden library dependencies

Core and Editor library targets MUST NOT:

- list or compile `component_map_editor/extensions/sample_pack/**`;
- list or compile workflow-specific runtime extensions;
- link to `customize_example` or an example runtime target;
- expose example fixtures, manifests, or domain-only generated protobufs as a generic public dependency;
- contain hard-coded workflow/business identifiers or behavior merely to support the example.

## Target ownership rules

- `cme_editor_core` owns generic editor contracts and infrastructure only.
- `cme_runtime_core` owns generic runtime contracts and infrastructure only.
- `customize_example_app` owns example editor providers, manifests, fixtures, and UI wiring.
- An example-owned runtime target owns example handler implementations and registration composition.
- Generic tests use generic doubles/contracts; example tests link example-owned sources explicitly.

## Evidence required

Boundary verification MUST include:

1. a clean library-only configure/build;
2. source-manifest and target-link scans for forbidden paths and identifiers;
3. a dependency graph showing one-way application-to-library dependencies;
4. an example-enabled build and focused example tests;
5. a generic registration test proving a non-workflow application can register and execute without library source changes.

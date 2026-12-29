# Generic Registration Contract

## Runtime registration

An integrating application supplies a process/component definition with:

- stable type identity and version;
- descriptor or schema;
- input and output message contracts;
- output keys and port information;
- application-owned factory or handler binding.

The application registers the definition through the generic runtime extension/handler registry. Registration rejects duplicate or incomplete definitions and publishes only validated definitions. At execution time, Core resolves the definition, creates the application-owned handler, supplies `RuntimeContext` and `RuntimeEmitter`, and reports outputs or structured diagnostics through the generic lifecycle.

Core MUST NOT interpret the business meaning of a handler, payload, status, dataset, retry rule, or workflow identifier.

## Editor registration

An integrating application may register:

- component type metadata;
- property schemas and defaults;
- connection policies;
- validation providers;
- action providers;
- execution-semantics descriptors;
- versioned extension manifests and packs.

The Editor registry validates compatibility, duplicate identities, and required contracts. Registered providers drive palette discovery, schema forms, authoring behavior, and early diagnostics. Editor MUST NOT execute domain business processes or hard-code workflow-specific forms.

## Lifecycle and diagnostics

- Registration failure returns an actionable error and does not publish a partial registration.
- Runtime handler failure produces a structured diagnostic tied to the event/component context.
- Runtime output is emitted through the generic emitter with declared output keys.
- Provider instances remain owned by the application for the lifetime required by the registry.

## Compatibility

Existing generic contract names and behavior remain the integration surface. Moved sample implementation headers are not promoted to generic APIs. Consumers that directly included them must either own an equivalent application implementation or depend on the example-owned target.

# ADR-CONTRACT-002 — Stored Object Contract

**Document Version:** 0.1  
**Interface Contract Version:** 0.1  
**Status:** Draft for Owner Review  
**Classification:** Tier 2 — Internal Component Interface  
**Governing Standard:** ADR-STD-001

## 1. Purpose

This contract defines the interface for storing, retrieving, and describing persistent stored objects within ADR.

A stored object is a discrete piece of digital content retained by ADR, including original input materials, documents, images, generated files, execution results, and supporting evidence.

The contract provides immutable content storage and version management independently of Task Repository, Task lifecycle management, and individual interaction threads.

### 1.1. Terminology

- **Stored Object.** A discrete piece of digital content persistently retained under this contract. This contract governs Stored Objects and their versions.
- **Approved Artifact.** A result that has attained an approval status, as used in Level 1 §5.5 ("Drafts and approved artifacts"). This is a status, not a storage concept.

The two concepts are distinct. This contract never determines, records, or implies the Approved-Artifact status of anything; it only stores, retrieves, and describes Stored Objects.

## 2. Responsibility and Boundary

The provider is responsible for:

- accepting and persistently storing stored object content;
- assigning stable references to logical stored objects and their individual versions;
- preserving stored versions without modification;
- retrieving content by version reference;
- providing descriptive metadata;
- ensuring content integrity.

The provider does not:

- interpret stored object content;
- make engineering decisions;
- manage Task lifecycle;
- own interaction threads or work histories;
- determine which version is accepted as an engineering result;
- manage relationships between stored objects and Tasks.

## 3. Stored Object Identity and Versioning

### 3.1 Logical Stored Object

A Logical Stored Object represents the continuing identity of a particular document or material across its versions.

It has a stable Logical Stored Object Reference.

A Logical Stored Object groups related versions but does not prescribe their ordering, acceptance status, or engineering significance.

### 3.2 Stored Object Version

A Stored Object Version represents one specific immutable instance of content.

Each version has its own unique Stored Object Reference.

The following rules apply:

1. A Stored Object Version MUST NOT be modified or overwritten after successful storage.
2. Creating a new version MUST NOT modify or invalidate previously stored versions.
3. Every version MUST be independently retrievable.
4. Multiple versions MAY originate from the same previous version.
5. Concurrent creation of independent versions MUST NOT require modification of existing versions.
6. Version identity MUST NOT depend on a globally sequential numbering scheme.
7. A new Logical Stored Object begins with its first version.
8. A new version MAY be added to an existing Logical Stored Object.

The contract does not prescribe a branching, merging, or version-numbering mechanism.

### 3.3 Reference Semantics

- Logical Stored Object Reference identifies a material across its versions.
- Stored Object Reference identifies one specific immutable version.

Both references MUST be stable and independent of physical storage location.

Neither reference identifies a Task, interaction thread, execution activity, or actor.

The Stored Object Reference MUST NOT expose backend-specific storage details.

## 4. Operations

### 4.1 Store

**Purpose:** Persist new stored object content.

**Input:**
- stored object content;
- optional Logical Stored Object Reference, to add the new version to an existing Logical Stored Object;
- optional reference to a Stored Object Version designated by the caller as the source of the new version;
- optional descriptive metadata.

**Successful result:**
- Logical Stored Object Reference;
- Stored Object Reference for the newly stored version;
- confirmation of successful persistence.

If no Logical Stored Object Reference is supplied, a new Logical Stored Object is created. The caller MAY designate an existing Stored Object Version as the source for its first version.

If an existing Logical Stored Object Reference is supplied, a new immutable version is created within that Logical Stored Object.

If a source version reference is supplied, it MUST identify an existing Stored Object Version. The source version need not belong to the Logical Stored Object the new version is added to or created within.

Creating a new version MUST NOT modify the source version.

A source version reference expresses the caller's designation of a source. The provider verifies only that it resolves to an existing Stored Object Version, and does not establish, record, or maintain a provenance model, a derivation graph, or a derivation relationship between stored objects.

The provider MUST NOT determine whether a new version supersedes, replaces, or is preferred over another version.

A successful response MUST NOT be returned before the content has been durably persisted according to §7.

### 4.2 Retrieve

**Purpose:** Retrieve a specific stored version.

**Input:**
- Stored Object Reference.

**Successful result:**
- exact stored content;
- sufficient information to verify its identity and integrity.

Retrieved content MUST correspond to the immutable version identified by the supplied reference.

The operation MUST NOT silently substitute another version, including a presumed latest version.

### 4.3 Describe

**Purpose:** Obtain descriptive information about a stored version without retrieving its full content.

**Input:**
- Stored Object Reference.

**Successful result:**
- Stored Object Reference;
- Logical Stored Object Reference;
- content size;
- media type, when known;
- integrity identifier;
- creation timestamp;
- optional descriptive metadata.

The provider MUST distinguish unavailable metadata from an stored object that does not exist.

## 5. Metadata

The minimum metadata associated with an Stored Object Version is:

| Field | Requirement |
|---|---|
| Stored Object Reference | Mandatory |
| Logical Stored Object Reference | Mandatory |
| Content size | Mandatory |
| Integrity Identifier | Mandatory |
| Creation timestamp | Mandatory |
| Media Type | Optional, when known |

Additional descriptive metadata MAY be recorded and retrieved.

The metadata model MUST permit future extension without changing the meaning of existing fields.

## 6. Integrity and Content Preservation

1. The provider MUST preserve stored content without implicit semantic transformation.
2. Retrieved content MUST be identical to the content accepted by Store.
3. The provider MUST expose an integrity identifier sufficient to verify content identity.
4. Content integrity MUST NOT depend solely on filenames or descriptive metadata.
5. Creating a new version MUST NOT alter earlier versions.
6. The integrity identifier MUST identify the stored content, not its logical document identity.

The specific integrity algorithm is not prescribed.

The provider MAY use content-addressable storage and deduplication internally, provided that these optimizations do not alter logical stored object identity, version identity, or externally observable behaviour.

## 7. Persistence Guarantees

A successful Store operation guarantees that:

- content has been persisted outside transient process memory;
- the returned Stored Object Reference can be used to retrieve the content after an ADR application restart;
- the content remains associated with the same immutable Stored Object Version.

This guarantee does not, by itself, cover physical destruction or loss of the underlying storage infrastructure.

Stronger guarantees, including protection against device failure, node loss, or disaster scenarios, require separate infrastructure requirements and design decisions.

A successful Store response MUST NOT represent merely an accepted upload, pending write, or queued storage operation.

## 8. Independence from Tasks and Interaction Threads

Stored Object storage is independent of Task lifecycle and interaction-thread lifecycle.

- Storing an stored object does not create or modify a Task.
- Creating a new stored object version does not modify a Task.
- Changing Task state does not modify stored object content.
- Completing, cancelling, or failing a Task does not automatically delete its stored objects.
- Ending or closing an interaction thread does not automatically delete its stored objects.
- An interaction thread does not own the lifetime of stored objects it references.
- Relationships between stored objects, Tasks, threads, and execution activities are managed outside this contract.

An Orchestrator-produced integrated result MUST be stored as an independently identifiable stored object. Its creation MUST NOT overwrite source materials or executor-produced stored objects.

## 9. Error Semantics

The provider MUST distinguish at least:

- invalid input;
- Logical Stored Object or Stored Object Version not found;
- storage or retrieval failure;
- integrity verification failure.

An error MUST NOT be reported as successful completion of the requested operation.

The provider MUST NOT silently substitute another stored object or version when a requested reference cannot be resolved.

## 10. Contract Invariants

1. Every successfully stored version has a unique Stored Object Reference.
2. Every version belongs to exactly one Logical Stored Object.
3. A Logical Stored Object can have multiple versions.
4. Stored versions are immutable.
5. Previously stored versions remain independently retrievable while retained.
6. A version reference always identifies the same content.
7. Concurrent creation of independent versions does not modify existing versions.
8. Stored Object identity is independent of Task and thread identity.
9. Stored Object persistence is independent of Task and thread lifecycle.
10. Storage operations do not exercise engineering or Task lifecycle authority.

## 11. Explicitly Out of Scope

This contract does not define:

- Task-to-stored object association;
- interaction-thread history and ownership;
- the system-wide provenance model;
- branching and merging operations;
- automatic version acceptance or selection;
- automatic deduplication requirements;
- deletion, archival, and retention policies;
- access-control and authorization policies;
- physical storage backend;
- upload transport or client protocol;
- content parsing, OCR, indexing, or semantic analysis;
- derived-stored object generation;
- backup and disaster recovery procedures.

These subjects require separate design decisions where applicable.

## 12. Conformance

An implementation conforms to this contract when:

- all three operations satisfy their specified semantics;
- immutable versioning is maintained;
- concurrent independent version creation does not overwrite existing content;
- all contract invariants hold;
- failure conditions are distinguishable;
- content identity and integrity can be verified;
- successful storage guarantees retrieval after ADR application restart;
- Task and interaction-thread lifecycle operations cannot implicitly alter stored object content.

Contract-specific verification scenarios MUST be established before implementation.

## 13. Architectural Placement

Stored Object Storage is a standalone software component classified as execution infrastructure (Level 1 §4.1). It is not a dedicated architectural element at Level 3 (Level 3 §6.3): that section holds that the category "persistence beyond the repository" is deliberately not modeled as a single architectural element, and Stored Object Storage is one specific, bounded capability within that category. Its concrete responsibility, boundary, and interaction design are developed at Level 4.

This interface is owned by the Stored Object Storage component. The concrete component boundary — its responsibilities, permitted dependencies, and interaction mechanisms — is deferred to Level 4 detailed design; its specification depth is proportionate to the interface's criticalness, complexity, and blast radius (ADR-STD-001 §9).

This contract must not be advanced to Review or Approved, and implementation must not begin against it, until:

- the Stored Object Storage component boundary is established at Level 4; and
- that component and this interface are recorded in the component inventory (see ADR-STD-001 §2).

Establishing the component boundary is a Level 4 task and is a precondition for advancing this contract. It does not change the semantics stated elsewhere in this document.

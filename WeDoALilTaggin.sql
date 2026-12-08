CREATE TABLE tags (
	id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
	val text NOT NULL
);

CREATE TABLE attributes (
	id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
	name_tag_id INTEGER NOT NULL,
	CONSTRAINT name_tag_fk FOREIGN KEY (name_tag_id) REFERENCES tags (id)
);

CREATE TABLE attribute_values (
	attribute_id INTEGER NOT NULL,
	value_tag_id INTEGER NOT NULL,
	CONSTRAINT attributes_pk PRIMARY KEY (attribute_id, value_tag_id),
	CONSTRAINT attribute_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),
	CONSTRAINT value_tag_fk FOREIGN KEY (value_tag_id) REFERENCES tags (id)
);

CREATE TABLE entities (
	id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT
);

CREATE TABLE entity_tags (
	entity_id INTEGER NOT NULL,
	tag_id INTEGER NOT NULL,
	CONSTRAINT entity_tags_pk PRIMARY KEY (entity_id, tag_id),
	CONSTRAINT tags_fk FOREIGN KEY (tag_id) REFERENCES tags (id),
	CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id)
);

CREATE TABLE entity_attributes (
	entity_id INTEGER NOT NULL,
	attribute_id INTEGER NOT NULL,
	CONSTRAINT entity_attributes_pk PRIMARY KEY (entity_id, attribute_id),
	CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),
	CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id)
);

CREATE TABLE entity_sub_entities (
	entity_id INTEGER NOT NULL,
	sub_entity_id INTEGER NOT NULL,
	CONSTRAINT entity_sub_entities_pk PRIMARY KEY (entity_id, sub_entity_id),
	CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id),
	CONSTRAINT sub_entity_id FOREIGN KEY (sub_entity_id) REFERENCES entities (id)
);

CREATE TABLE files (
	id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
	filepath TEXT NOT NULL
);

CREATE TABLE file_tags (
	file_id INTEGER NOT NULL,
	tag_id INTEGER NOT NULL,
	CONSTRAINT file_tags_pk PRIMARY KEY (file_id, tag_id),
	CONSTRAINT tags_fk FOREIGN KEY (tag_id) REFERENCES tags (id),
	CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)
);

CREATE TABLE file_attributes (
	file_id INTEGER NOT NULL,
	attribute_id INTEGER NOT NULL,
	CONSTRAINT file_attributes_pk PRIMARY KEY (file_id, attribute_id),
	CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),
	CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)
);

CREATE TABLE file_entities (
	file_id INTEGER NOT NULL,
	entity_id INTEGER NOT NULL,
	CONSTRAINT file_entities_pk PRIMARY KEY (file_id, entity_id),
	CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id),
	CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)
);

CREATE TABLE file_media_meta (
  file_id INTEGER NOT NULL PRIMARY KEY,
  duration_ms INTEGER,
  FOREIGN KEY (file_id) REFERENCES files(id)
);

CREATE TABLE file_tag_spans (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  file_id INTEGER NOT NULL,
  tag_id INTEGER NOT NULL,
  start_ms INTEGER NOT NULL,
  end_ms INTEGER NOT NULL,
  CHECK (start_ms >= 0 AND end_ms >= start_ms),
  FOREIGN KEY (file_id) REFERENCES files(id),
  FOREIGN KEY (tag_id) REFERENCES tags(id)
);
CREATE INDEX idx_file_tag_spans_file ON file_tag_spans(file_id);
CREATE INDEX idx_file_tag_spans_file_tag ON file_tag_spans(file_id, tag_id);

CREATE TABLE file_entity_spans (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  file_id INTEGER NOT NULL,
  entity_id INTEGER NOT NULL,
  start_ms INTEGER NOT NULL,
  end_ms INTEGER NOT NULL,
  CHECK (start_ms >= 0 AND end_ms >= start_ms),
  FOREIGN KEY (file_id) REFERENCES files(id),
  FOREIGN KEY (entity_id) REFERENCES entities(id)
);
CREATE INDEX idx_file_entity_spans_file ON file_entity_spans(file_id);
CREATE INDEX idx_file_entity_spans_file_entity ON file_entity_spans(file_id, entity_id);

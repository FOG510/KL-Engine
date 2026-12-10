//reads the words an SDL text event points to
const char *kt_event_text(const unsigned char *event) {
    return *(const char *const *)(event + 24);
} 
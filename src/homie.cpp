
#include <Arduino.h>
#include "homie.h"

HOMIE_Property::HOMIE_Property(const char* name) {
  strlcpy(_name, name, sizeof(_name));
  for(int i = 0; i < strlen(_name); ++i) {
    _name[i] = tolower(_name[i]);
  }
  description(name);
  _settable = false;
  _retained = true;
  datatype("integer");
  format("");
  unit("");
  ID(_name);
  _only_direct = false;
  _get_callback = nullptr;
  _set_callback = nullptr;
}

HOMIE_Property& HOMIE_Property::description(const char* description) {
  strlcpy(_description, description, sizeof(_description));
  return *this;
}

HOMIE_Property& HOMIE_Property::settable(bool settable) {
  _settable = settable;
  return *this;
}

HOMIE_Property& HOMIE_Property::retained(bool retained) {
  _retained = retained;
  return *this;
}

HOMIE_Property& HOMIE_Property::onlyDirect(bool direct) {
  _only_direct = direct;
  return *this;
}

HOMIE_Property& HOMIE_Property::datatype(const char* datatype) {
  strlcpy(_datatype, datatype, sizeof(_datatype));
  return *this;
}

HOMIE_Property& HOMIE_Property::format(const char* format) {
  strlcpy(_format, format, sizeof(_format));
  return *this;
}

HOMIE_Property& HOMIE_Property::unit(const char* unit) {
  strlcpy(_unit, unit, sizeof(_unit));
  return *this;
}

HOMIE_Property& HOMIE_Property::ID(const char* id) {
  strlcpy(_ID, id, sizeof(_ID));
  return *this;
}

HOMIE_Property& HOMIE_Property::setSetCallback(void (*callback)(HOMIE_Property* prop, const char* msg)) {
  _set_callback = callback;
  return *this;
}

HOMIE_Property& HOMIE_Property::setGetCallback(bool (*callback)(HOMIE_Property* prop, char* result)) {
  _get_callback = callback;
  return *this;
}

const char* HOMIE_Property::getName() {
  return _name;
}

const char* HOMIE_Property::getDatatype() {
  return _datatype;
}

const char* HOMIE_Property::getFormat() {
  return _format;
}

const char* HOMIE_Property::getUnit() {
  return _unit;
}

const char* HOMIE_Property::getID() {
  return(_ID);
}

bool HOMIE_Property::settable() {
  return _settable;
}

bool HOMIE_Property::retained() {
  return _retained;
}

void HOMIE_Property::processSet(const char* topic, const char* msg) {
  char* p = strchr(topic, '/');
  if(!p) {
    return;
  }
  int len = p - topic;
  if(strlen(_name) != len) {
    return;
  }
  if(strncmp(topic, _name, p - topic)) {
    return;
  }
  if(strcmp(p, "/set")) {
    return;
  }
  if(_settable && _set_callback) {
    _set_callback(this, msg);
  }
}

void HOMIE_Property::publishValue(const char* topic, AsyncMqttClient* mqttClient, bool direct) {
  if(_only_direct && !direct) {
    return;
  }
  char my_topic[strlen(topic) + strlen(_name) + 2];
  strlcpy(my_topic, topic, sizeof(my_topic));
  strlcat(my_topic, "/", sizeof(my_topic));
  strlcat(my_topic, _name, sizeof(my_topic));
  if(_get_callback) {
    char result_msg[HOMIE_GET_RESULT_SIZE];
    result_msg[0] = '\0';
    if(_get_callback(this, result_msg)) {
      mqttClient->publish(my_topic, 1, _retained, result_msg);
    }
  }
}

void HOMIE_Property::unpublishConfig(const char* topic, AsyncMqttClient* mqttClient) {
  char my_topic[strlen(topic) + strlen(_name) + 2];
  strlcpy(my_topic, topic, sizeof(my_topic));
  strlcat(my_topic, "/", sizeof(my_topic));
  strlcat(my_topic, _name, sizeof(my_topic));
  sub_publish(mqttClient, my_topic, "/$name", "", true);
  sub_publish(mqttClient, my_topic, "/$settable", "", true);
  sub_publish(mqttClient, my_topic, "/$datatype", "", true);
  sub_publish(mqttClient, my_topic, "/$retained", "", true);
  if(strlen(_format)) {
    sub_publish(mqttClient, my_topic, "/$format", "", true);
  }
  if(strlen(_unit)) {
    sub_publish(mqttClient, my_topic, "/$unit", "", true);
  }
  if(_settable) {
    strlcat(my_topic, "/set", sizeof(my_topic));
    mqttClient->unsubscribe(my_topic);
  }
}

void HOMIE_Property::publishConfig(const char* topic, AsyncMqttClient* mqttClient) {
  char my_topic[strlen(topic) + strlen(_name) + 6]; //also space for "/set"
  strlcpy(my_topic, topic, sizeof(my_topic));
  strlcat(my_topic, "/", sizeof(my_topic));
  strlcat(my_topic, _name, sizeof(my_topic));
  sub_publish(mqttClient, my_topic, "/$name", _description, true);
  sub_publish(mqttClient, my_topic, "/$settable", _settable ? "true" : "false", true);
  // always sent, also if true (the default): otherwise a "false" from an older firmware stays on the broker
  sub_publish(mqttClient, my_topic, "/$retained", _retained ? "true" : "false", true);
  sub_publish(mqttClient, my_topic, "/$datatype", _datatype, true);
  if(strlen(_format)) {
    sub_publish(mqttClient, my_topic, "/$format", _format, true);
  }
  if(strlen(_unit)) {
    sub_publish(mqttClient, my_topic, "/$unit", _unit, true);
  }
  if(_settable) {
    strlcat(my_topic, "/set", sizeof(my_topic));
    mqttClient->subscribe(my_topic, 1);
  }
}

void HOMIE_Property::sub_publish(AsyncMqttClient* mqttClient, const char* topic, const char* subtopic, const char* msg, bool retain) {
  if (!mqttClient->connected()) {
    return;
  }
  char new_subtopic[strlen(topic) + strlen(subtopic) + 2];
  strlcpy(new_subtopic, topic, sizeof(new_subtopic));
  strlcat(new_subtopic, subtopic, sizeof(new_subtopic));
  mqttClient->publish(new_subtopic, 1, retain, msg);
}

//////////////////////////////////////

HOMIE_Node::HOMIE_Node(const char* name) {
  strlcpy(_name, name, sizeof(_name));
  for(int i = 0; i < strlen(_name); ++i) {
    _name[i] = tolower(_name[i]);
  }
  description(name);
  type("");
}

HOMIE_Node& HOMIE_Node::description(const char* name) {
  strlcpy(_description, name, sizeof(_description));
  return *this;
}

HOMIE_Node& HOMIE_Node::type(const char* type) {
  strlcpy(_type, type, sizeof(_type));
  return *this;
}

void HOMIE_Node::addProperty(HOMIE_Property* prop) {
  _properties.push_back(prop);
}

void HOMIE_Node::removeProperties() {
  for(auto it : _properties) {
    delete it;
  }
  _properties.clear();
}

const char* HOMIE_Node::getName() {
  return(_name);
}

void HOMIE_Node::processSet(const char* topic, const char* msg) {
  char* p = strchr(topic, '/');
  //int idx = topic.indexOf("/");
  if(!p) {
    return;
  }
  int len = p - topic;
  if(strlen(_name) != len) {
    return;
  }
  if(strncmp(topic, _name, p - topic)) {
    return;
  }
  for(auto it : _properties) {
    it->processSet(p + 1, msg);
  }
}

void HOMIE_Node::publishValue(const char* topic, AsyncMqttClient* mqttClient, HOMIE_Property* ident) {
  char new_topic[strlen(topic) + strlen(_name) + 2];
  strlcpy(new_topic, topic, sizeof(new_topic));
  strlcat(new_topic, "/", sizeof(new_topic));
  strlcat(new_topic, _name, sizeof(new_topic));
  for(auto it : _properties) {
    if(!ident) {
      it->publishValue(new_topic, mqttClient);
    } else if(ident == it) {
      it->publishValue(new_topic, mqttClient, true);
    }
  }
}

void HOMIE_Node::unpublishConfig(const char* topic, AsyncMqttClient* mqttClient) {
  char new_topic[strlen(topic) + strlen(_name) + 2];
  strlcpy(new_topic, topic, sizeof(new_topic));
  strlcat(new_topic, "/", sizeof(new_topic));
  strlcat(new_topic, _name, sizeof(new_topic));
  //strncat(subtopic, )
  sub_publish(mqttClient, new_topic, "/$name", "", true);
  sub_publish(mqttClient, new_topic, "/$type", "", true);
  sub_publish(mqttClient, new_topic, "/$properties", "", true);
  for(auto it : _properties) {
    it->unpublishConfig(new_topic, mqttClient);
  }
}

void HOMIE_Node::publishConfig(const char* topic, AsyncMqttClient* mqttClient) {
  char new_topic[strlen(topic) + strlen(_name) + 2];
  strlcpy(new_topic, topic, sizeof(new_topic));
  strlcat(new_topic, "/", sizeof(new_topic));
  strlcat(new_topic, _name, sizeof(new_topic));
  sub_publish(mqttClient, new_topic, "/$name", _description, true);
  sub_publish(mqttClient, new_topic, "/$type", _type, true);
  int l = 1; // terminating null, also for an empty list
  for(auto it : _properties) {
    l += strlen(it->getName()) + 1;
  }
  char props[l];
  props[0] = '\0';
  bool first = true;
  for(auto it : _properties) {
    if(!first) {
      strlcat(props, ",", sizeof(props));
    }
    strlcat(props, it->getName(), sizeof(props));
    first  = false;
  }

  sub_publish(mqttClient, new_topic, "/$properties", props, true);
  for(auto it : _properties) {
    it->publishConfig(new_topic, mqttClient);
  }
}

void HOMIE_Node::sub_publish(AsyncMqttClient* mqttClient, const char* topic, const char* subtopic, const char* msg, bool retain) {
  if (!mqttClient->connected()) {
    return;
  }
  char new_subtopic[strlen(topic) + strlen(subtopic) + 2];
  strlcpy(new_subtopic, topic, sizeof(new_subtopic));
  strlcat(new_subtopic, subtopic, sizeof(new_subtopic));
  mqttClient->publish(new_subtopic, 1, retain, msg);
}


////////////////////////////////////////

HOMIE_Device::HOMIE_Device(const char* mqtt_server, uint16_t mqtt_port) : _mqtt_port(mqtt_port) {
  getThis(this);
  strlcpy(_mqtt_server, mqtt_server, sizeof(_mqtt_server)); // we need permanent allocated char*
  _mqttClient = nullptr;
  _heartbeat_interval_ms = MQTT_HEARTBEAT;
  _reconnect_count = 0;
  _connect_start = 0;
  _nodes_mutex = xSemaphoreCreateRecursiveMutex();
}

void HOMIE_Device::lockNodes() {
  xSemaphoreTakeRecursive(_nodes_mutex, portMAX_DELAY);
}

void HOMIE_Device::unlockNodes() {
  xSemaphoreGiveRecursive(_nodes_mutex);
}

HOMIE_Device& HOMIE_Device::addNode(HOMIE_Node* node) {
  lockNodes();
  _nodes.push_back(node);
  unlockNodes();
  return *this;
}

// must not be called from a set/get callback: the caller is iterating over _nodes
bool HOMIE_Device::removeNode(const char* name) {
  HOMIE_Node* p = nullptr;
  lockNodes();
  for(auto it : _nodes) {
    if(!strcmp(it->getName(), name)) {
      p = it;
      break;
    }
  }
  if(!p) {
    unlockNodes();
    return false;
  }
  if(_mqttClient) {
    p->unpublishConfig(_fullbase, _mqttClient);
  }
  std::erase(_nodes, p);
  unlockNodes();
  p->removeProperties();
  delete p;
  publishConfig();
  return true;
}

HOMIE_Device& HOMIE_Device::setFirmware(const char* fw) {
  strlcpy(_firmware, fw, sizeof(_firmware));
  return *this;
}

HOMIE_Device& HOMIE_Device::setVersion(const char* ver) {
  strlcpy(_version, ver, sizeof(_version));
  return *this;
}

// create a static object pointer
HOMIE_Device* HOMIE_Device::getThis(HOMIE_Device* me) {
  static HOMIE_Device* p_me;
  if(me) {
    p_me = me;
  }
  return p_me;
}

void HOMIE_Device::s_onConnect(bool sessionPresent) {
  getThis()->onConnect(sessionPresent);
}

void HOMIE_Device::onConnect(bool sessionPresent) {
  //Serial.println("Connected to MQTT.");
  //Serial.print("Session present: ");
  //Serial.println(sessionPresent);
  publishConfig();
  lockNodes();
  for(auto it : _nodes) {
    it->publishValue(_fullbase, _mqttClient);
  }
  unlockNodes();
  xTimerStart(_mqttHeartbeatTimer, 0);
  _reconnect_count = 0;
  _connect_start = 0;
}

void HOMIE_Device::s_onDisconnect(AsyncMqttClientDisconnectReason reason) {
  xTimerStop(getThis()->_mqttHeartbeatTimer, 0);
}

void HOMIE_Device::s_onMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
  getThis()->onMessage(topic, payload, properties, len, index, total);
}

void HOMIE_Device::onMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
  // only complete, small payloads: pl lives on the AsyncTCP task stack
  if(!len || (len != total) || (len > MQTT_MAX_SET_PAYLOAD)) {
    return;
  }
  size_t base_len = strlen(_fullbase);
  // topic must be "<fullbase>/<something>"; also rejects "<fullbase>" alone and "<fullbase>2/..."
  if(strncmp(topic, _fullbase, base_len) || (topic[base_len] != '/')) {
    return;
  }
  char pl[len + 1];
  memcpy(pl, payload, len); // payload is not null terminated
  pl[len] = '\0';
  const char* new_topic = &topic[base_len + 1];
  lockNodes();
  for(auto it : _nodes) {
    it->processSet(new_topic, pl);
  }
  unlockNodes();
}

void HOMIE_Device::s_Heartbeat(TimerHandle_t timer) {
  getThis()->Heartbeat();
}

// runs only while connected (started in onConnect, stopped in onDisconnect);
// reconnecting is done by the always running reconnect timer, see connect()
void HOMIE_Device::Heartbeat() {
  if (connected()) {
    sub_publish("/$stats/uptime", millis()/1000, true);
    // TODO handle additional stats
  }
}

void HOMIE_Device::setHeartbeatInterval(uint32_t hb_time_ms) {
  _heartbeat_interval_ms = hb_time_ms;
}


void HOMIE_Device::begin(const char* name, const char* base) {
  strlcpy(_name, name, sizeof(_name));
  strlcpy(_fullbase, base, sizeof(_fullbase));
  strlcat(_fullbase, "/", sizeof(_fullbase));
  strlcat(_fullbase, name, sizeof(_fullbase));
  strlcpy(_will_topic, _fullbase, sizeof(_will_topic)); // we need permanent allocated char*
  strlcat(_will_topic, "/$state", sizeof(_will_topic));
  _mqttClient = new AsyncMqttClient();
  _mqttClient->setServer(_mqtt_server, _mqtt_port);
  _mqttClient->setWill(_will_topic, 1, true, _last_will);
  _mqttClient->onConnect(s_onConnect);
  _mqttClient->onDisconnect(s_onDisconnect);
  _mqttClient->onMessage(s_onMessage);
  _mqttReconnectTimer = xTimerCreate("mqttReconnTimer", pdMS_TO_TICKS(MQTT_RECONNECT), pdTRUE, (void*)0, s_connect);
  _mqttHeartbeatTimer = xTimerCreate("mqttHBTimer", pdMS_TO_TICKS(_heartbeat_interval_ms), pdTRUE, (void*)0, s_Heartbeat);
  if(WiFi.isConnected()) {
    _mqttClient->connect();
  }
  xTimerStart(_mqttReconnectTimer, 0);
}

void HOMIE_Device::s_connect(TimerHandle_t timer) {
  getThis()->connect();
}

void HOMIE_Device::connect() {
  if(!_mqttClient) {
    return;
  }
  if(_mqttClient->connected()) {
    _connect_start = 0;
    return;
  }
  if(!WiFi.isConnected()) {
    return;
  }
  uint32_t now = millis();
  if(!_connect_start) {
    _connect_start = now;
  } else if((now - _connect_start) > MQTT_CONNECT_TIMEOUT) {
    // AsyncMqttClient stays in CONNECTING forever if the TCP/DNS connect fails without
    // a disconnect callback, and then ignores every connect(). A forced disconnect
    // resets its state to DISCONNECTED, so the connect() below starts a new attempt.
    _mqttClient->disconnect(true);
    _connect_start = now;
  }
  _reconnect_count++;
  _mqttClient->connect();
}

bool HOMIE_Device::connected() {
  return _mqttClient && _mqttClient->connected();
}

int HOMIE_Device::reconnectCount() {
  return _reconnect_count;
}

void HOMIE_Device::publishConfig() {
  sub_publish("/$state", "init", true);
  sub_publish("/$homie", "3.0.1", true);
  sub_publish("/$name", _name, true);
  sub_publish("/$localip", WiFi.localIP().toString().c_str(), true);
  sub_publish("/$mac", WiFi.macAddress().c_str(), true);
  sub_publish("/$fw/name", _firmware, true);
  sub_publish("/$fw/version", _version, true);
  sub_publish("/$implementation", "arduino esp32", true);
  sub_publish("/$stats", "uptime", true);
  sub_publish("/$stats/uptime", millis()/1000, true);
  sub_publish("/$stats/interval", _heartbeat_interval_ms/1000, true);
  lockNodes();
  int l = 1; // terminating null, also for an empty list
  for(auto it : _nodes) {
    l += strlen(it->getName()) + 1;
  }
  char nodes[l];
  nodes[0] = '\0';
  bool first = true;
  for(auto it : _nodes) {
    if(!first) {
      strlcat(nodes, ",", sizeof(nodes));
    }
    strlcat(nodes, it->getName(), sizeof(nodes));
    first  = false;
  }
  sub_publish("/$nodes", nodes, true);
  if(_mqttClient) {
    for(auto it : _nodes) {
      it->publishConfig(_fullbase, _mqttClient);
    }
  }
  unlockNodes();
  sub_publish("/$state", "ready", true);
}

void HOMIE_Device::sub_publish(const char* subtopic, const char* msg, bool retain) {
  if (!connected()) {
    return;
  }
  char buffer[strlen(_fullbase) + strlen(subtopic) + 2];
  strlcpy(buffer, _fullbase, sizeof(buffer));
  strlcat(buffer, subtopic, sizeof(buffer));
  _mqttClient->publish(buffer, 1, retain, msg);
}

void HOMIE_Device::sub_publish(const char* subtopic, int data, bool retain) {
  char str[12];
  sub_publish( subtopic, itoa(data, str, 10), retain);
}

void HOMIE_Device::sendUpdates(HOMIE_Property* ident) {
  if(!connected()) {
    return;
  }
  lockNodes();
  for(auto it : _nodes) {
    it->publishValue(_fullbase, _mqttClient, ident);
  }
  unlockNodes();
}

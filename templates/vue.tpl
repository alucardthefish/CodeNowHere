!!cnh {"suffix":"vue"}
<!--
**************************************************************************************************************
File: {{ cnh_file }}
Author: {{ cnh_name }}
Created: {{ cnh_date }}
{% if exists("cnh_has_copyright") %}
{{ cnh_has_copyright }}
{% endif %}
{% if exists("cnh_description") %}
Description: {{ cnh_description }}
{% endif %}
**************************************************************************************************************
-->

<template>
  <div class="hello-world">
    <h1>Hello, World!</h1>
  </div>
</template>

<style scoped>
.hello-world {
  font-family: sans-serif;
}
</style>

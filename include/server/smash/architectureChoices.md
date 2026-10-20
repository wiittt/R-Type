
- MULTI-THREADING:

Using the basic "std::thread" because it does not require additional third party libs and handles Intel as well as Amd cpus.
Third-party multi-threading libs (like "boost" for eg.) do not bring any usefull functionalities needed in the project.

Using a queue for packets so there is no race condition. One access to the queue allow at once.
<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Debug</title>
</head>

<body>
	
	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>

	<div class="row">
	  <div class="col-md-6">
		<h3>Debug</h3>
		<table class="table table-hover table-condensed">
			<tr >
				<td colspan=2>
				<textarea id="debug_info" spellcheck="false" rows="26" cols="120" style="border-color: #0051f3;background-color:#fff; font-size:13px"></textarea>
				</td>
			</tr>
			<tr>
				<td>
					<input type="text" id="cmd_str" style="width:550px;height:50px" placeholder="Input *help and enter for more help info ...">
				</td>
				<td>
					<button class="btn-lg btn-primary" id="btn_set_debug_cmd">
					Send
					</button>
					&nbsp;&nbsp;
					<button class="btn-lg btn-success" id="btn_clear">
					Clear
					</button>
				</td>
			</tr>
		</table>
	  </div>

	  <div class="col-md-6">
	  </div>
	</div>

	<nav class="navbar navbar-default">
	<p class="text-center" style="margin-top:15px; color:#ccc">
		NeoPhotonics &copy; <?php echo date("Y") ?> 
	</p>
	</nav>
	
	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
		function check_connect_status()
		{
			$("#info_bar").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text").html("Please check COM port connectivity ...");
					$("#info_bar").show();
				}

			});
		}

		function send_cmd(){
			cmd_str = $("#cmd_str").val()
			$.post("cgi/cgi_debug.php?opt=set_debug_cmdstr",
				{
					cmd_str:cmd_str
				},
				function(data,status){
					console.log("data: " + data);
					if(data == 'connect_error')
					{
						$("#info_bar_text").html("COM port connect error ...");
						$("#info_bar").show();
						location.href="#info_bar";
						return false;
					}
					else
					{
						$("#debug_info").append(data.replace(/\\r\\n/g, "\n") + "\n");
					}

					var textarea = document.getElementById('debug_info');
					textarea.scrollTop = textarea.scrollHeight;
					
			});
		}


		$(document).ready(function(){
			check_connect_status();

			$("#info_bar").hide();

			$("#btn_clear").click(function(){
				$("#debug_info").html("");
			})

			document.onkeydown = function(e){ 
				var ev = document.all ? window.event : e;
				if(ev.keyCode==13) {
					send_cmd();
				}
			}

			$("#btn_set_debug_cmd").click(function(){
				send_cmd();
			})
		});
	</script>

</body>
</html>